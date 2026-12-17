#include "updater/app_bundle.h"

#include <string_view>
#include <system_error>

#include "updater/update_paths.h"
#include "updater/update_platform.h"

#ifdef __APPLE__
#include <cerrno>
#include <fcntl.h>
#include <memory>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;
#endif

namespace trg::update {

std::filesystem::path AppBundleOfInstallDir(const std::filesystem::path& install_dir) {
  if (install_dir.filename() != "MacOS") {
    return {};
  }
  const std::filesystem::path contents = install_dir.parent_path();
  if (contents.filename() != "Contents") {
    return {};
  }
  const std::filesystem::path bundle = contents.parent_path();
  if (bundle.extension() != ".app" || bundle.stem().empty()) {
    return {};
  }
  return bundle;
}

#ifndef __APPLE__

bool ApplyAppBundleUpdate(const std::filesystem::path&, const std::filesystem::path&,
                          const std::vector<std::string>&, unsigned long, std::string& error) {
  error = "Disk image updates are only available on macOS.";
  return false;
}

#else

namespace {

namespace fs = std::filesystem;

struct ToolResult {
  int status = -1;
  std::string output;
};

// Runs a system tool without a shell, keeps its standard output, and drops its standard error.
ToolResult RunTool(const std::vector<std::string>& arguments) {
  ToolResult result;
  int pipe_fds[2];
  if (pipe(pipe_fds) != 0) {
    return result;
  }
  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_adddup2(&actions, pipe_fds[1], STDOUT_FILENO);
  posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
  posix_spawn_file_actions_addclose(&actions, pipe_fds[0]);
  posix_spawn_file_actions_addclose(&actions, pipe_fds[1]);
  std::vector<std::string> storage = arguments;
  std::vector<char*> argv;
  for (std::string& argument : storage) {
    argv.push_back(argument.data());
  }
  argv.push_back(nullptr);
  pid_t pid = 0;
  const int spawned = posix_spawn(&pid, storage.front().c_str(), &actions, nullptr, argv.data(), environ);
  posix_spawn_file_actions_destroy(&actions);
  close(pipe_fds[1]);
  if (spawned != 0) {
    close(pipe_fds[0]);
    return result;
  }
  char buffer[4096];
  for (ssize_t count; (count = read(pipe_fds[0], buffer, sizeof(buffer))) > 0;) {
    result.output.append(buffer, size_t(count));
  }
  close(pipe_fds[0]);
  int status = 0;
  while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
  }
  result.status = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
  return result;
}

bool Succeeds(const std::vector<std::string>& arguments) { return RunTool(arguments).status == 0; }

std::string PlistString(const fs::path& plist, const char* key) {
  ToolResult result =
      RunTool({"/usr/libexec/PlistBuddy", "-c", std::string("Print :") + key, plist.string()});
  if (result.status != 0) {
    return {};
  }
  while (!result.output.empty() && (result.output.back() == '\n' || result.output.back() == '\r')) {
    result.output.pop_back();
  }
  return result.output;
}

bool SignatureHolds(const fs::path& app) {
  return Succeeds({"/usr/bin/codesign", "--verify", "--deep", "--strict", app.string()});
}

// The disk image, attached read-only at a folder of ours and detached again when this goes out of scope.
class MountedImage {
 public:
  MountedImage(const fs::path& image, const fs::path& mount_point) : mount_point_(mount_point) {
    std::error_code ec;
    fs::create_directories(mount_point_, ec);
    if (ec) {
      return;
    }
    mounted_ = Succeeds({"/usr/bin/hdiutil", "attach", "-nobrowse", "-readonly", "-noautoopen", "-noverify",
                         "-mountpoint", mount_point_.string(), image.string()});
    if (!mounted_) {
      fs::remove(mount_point_, ec);
    }
  }
  MountedImage(const MountedImage&) = delete;
  MountedImage& operator=(const MountedImage&) = delete;
  ~MountedImage() { Detach(); }

  bool mounted() const { return mounted_; }
  const fs::path& path() const { return mount_point_; }

  void Detach() {
    if (!mounted_) {
      return;
    }
    if (!Succeeds({"/usr/bin/hdiutil", "detach", "-quiet", mount_point_.string()})) {
      Succeeds({"/usr/bin/hdiutil", "detach", "-quiet", "-force", mount_point_.string()});
    }
    std::error_code ec;
    fs::remove(mount_point_, ec);
    mounted_ = false;
  }

 private:
  fs::path mount_point_;
  bool mounted_ = false;
};

// The one app in the image (the Applications shortcut is a link and does not count).
fs::path OnlyAppIn(const fs::path& folder) {
  fs::path found;
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator(folder, ec)) {
    if (entry.is_symlink(ec) || !entry.is_directory(ec) || entry.path().extension() != ".app") {
      continue;
    }
    if (!found.empty()) {
      return {};
    }
    found = entry.path();
  }
  return found;
}

// Starts the program in a session of its own after `wait_for_exit` has ended (at most 30 seconds are waited), without
// the update test variables. It must not run beside the old app, and must not end with it: its input and output are
// detached because the old app's standard output is a pipe to its log, which breaks (SIGPIPE) when that app exits.
bool StartAfterExit(const fs::path& executable, const std::vector<std::string>& arguments, unsigned long wait_for_exit,
                    std::string& error) {
  std::string unset;
  for (const std::string_view name : kUpdateTestVariables) {
    unset += " " + std::string(name);
  }
  const std::string script = "pid=\"$1\"; shift; unset" + unset +
                             "; n=0; while [ \"$pid\" -gt 0 ] && kill -0 \"$pid\" 2>/dev/null && [ $n -lt 150 ]; do "
                             "sleep 0.2; n=$((n+1)); done; exec \"$@\" </dev/null >/dev/null 2>&1";
  std::vector<std::string> storage = {"/bin/sh", "-c", script, "osl-restart", std::to_string(wait_for_exit),
                                      executable.string()};
  storage.insert(storage.end(), arguments.begin(), arguments.end());
  std::vector<char*> argv;
  for (std::string& argument : storage) {
    argv.push_back(argument.data());
  }
  argv.push_back(nullptr);
  posix_spawnattr_t attributes;
  posix_spawnattr_init(&attributes);
  posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSID);
  pid_t pid = 0;
  const int result = posix_spawn(&pid, "/bin/sh", nullptr, &attributes, argv.data(), environ);
  posix_spawnattr_destroy(&attributes);
  if (result != 0) {
    error = "Could not start the program (" + std::to_string(result) + ").";
    return false;
  }
  return true;
}

fs::path Sibling(const fs::path& app, int attempt, const char* kind) {
  fs::path path = app;
  path += ".trg-update-" + std::to_string(CurrentProcessId()) + "-" + std::to_string(attempt) + "." + kind;
  return path;
}

}  // namespace

bool ApplyAppBundleUpdate(const fs::path& disk_image, const fs::path& installed_app,
                          const std::vector<std::string>& arguments, unsigned long wait_for_exit, std::string& error) {
  error.clear();
  std::error_code ec;
  if (!IsRegularFile(disk_image)) {
    error = "The downloaded disk image is missing.";
    return false;
  }
  if (installed_app.extension() != ".app" || !fs::is_directory(installed_app, ec) || fs::is_symlink(installed_app, ec)) {
    error = "The installed app could not be found.";
    return false;
  }
  const fs::path installed_plist = installed_app / "Contents" / "Info.plist";
  const std::string identifier = PlistString(installed_plist, "CFBundleIdentifier");
  if (identifier.empty()) {
    error = "The installed app has no bundle identifier.";
    return false;
  }

  fs::path temporary;
  fs::path backup;
  bool found = false;
  for (int attempt = 0; attempt < 100 && !found; ++attempt) {
    temporary = Sibling(installed_app, attempt, "tmp");
    backup = Sibling(installed_app, attempt, "backup");
    found = !fs::exists(temporary, ec) && !fs::exists(backup, ec);
    ec.clear();
  }
  if (!found) {
    error = "Cannot find a free temporary name next to the installed app.";
    return false;
  }

  MountedImage image(disk_image, disk_image.parent_path() / ("mount-" + std::to_string(CurrentProcessId())));
  if (!image.mounted()) {
    error = "The disk image could not be opened.";
    return false;
  }
  const fs::path new_app = OnlyAppIn(image.path());
  if (new_app.empty()) {
    error = "The disk image does not hold exactly one app.";
    return false;
  }
  const fs::path new_plist = new_app / "Contents" / "Info.plist";
  if (PlistString(new_plist, "CFBundleIdentifier") != identifier) {
    error = "The disk image holds a different app.";
    return false;
  }
  const std::string executable_name = PlistString(new_plist, "CFBundleExecutable");
  if (executable_name.empty() || executable_name == "." || executable_name == ".." ||
      executable_name.find('/') != std::string::npos) {
    error = "The new app has no program to start.";
    return false;
  }
  if (!SignatureHolds(new_app)) {
    error = "The new app's signature is not valid.";
    return false;
  }

  if (!Succeeds({"/usr/bin/ditto", new_app.string(), temporary.string()})) {
    fs::remove_all(temporary, ec);
    error = "Cannot copy the new app next to the installed one.";
    return false;
  }
  // The copy came from our own download, but the flag would make macOS ask again at the first start.
  RunTool({"/usr/bin/xattr", "-dr", "com.apple.quarantine", temporary.string()});
  if (!SignatureHolds(temporary)) {
    fs::remove_all(temporary, ec);
    error = "The copied app's signature is not valid.";
    return false;
  }
  if (access((temporary / "Contents" / "MacOS" / executable_name).c_str(), X_OK) != 0) {
    fs::remove_all(temporary, ec);
    error = "The new app has no program to start.";
    return false;
  }
  image.Detach();

  if (rename(installed_app.c_str(), backup.c_str()) != 0) {
    fs::remove_all(temporary, ec);
    error = "Cannot move the installed app aside.";
    return false;
  }
  if (rename(temporary.c_str(), installed_app.c_str()) != 0) {
    const bool restored = rename(backup.c_str(), installed_app.c_str()) == 0;
    fs::remove_all(temporary, ec);
    error = restored ? "Cannot put the new app in place."
                     : "Cannot put the new app in place. The previous app is at " + backup.string();
    return false;
  }

  std::string launch_error;
  if (!StartAfterExit(installed_app / "Contents" / "MacOS" / executable_name, arguments, wait_for_exit, launch_error)) {
    const fs::path failed = Sibling(installed_app, 0, "failed");
    if (rename(installed_app.c_str(), failed.c_str()) == 0 && rename(backup.c_str(), installed_app.c_str()) == 0) {
      fs::remove_all(failed, ec);
      error = launch_error;
    } else {
      error = launch_error + " The previous app could not be restored.";
    }
    return false;
  }
  fs::remove_all(backup, ec);
  return true;
}

#endif

}  // namespace trg::update
