/* Title menu Exit Game: the Refined and Classic title menus get EXIT GAME as their last item, in the slot of the
 * game's unused INSTALL row. The sites are found by their code, so every game build is covered the same way. */
#ifndef OSL_TITLE_MENU_EXIT_H
#define OSL_TITLE_MENU_EXIT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    OSL_TITLE_EXIT_STUB_BYTES = 0x1000,
    OSL_TITLE_EXIT_MAX_PATCHES = 16,
    OSL_TITLE_EXIT_PATCH_BYTES = 24,
    OSL_TITLE_EXIT_PLAN_STUB_BYTES = 256
};

typedef struct {
    uint64_t at;
    uint8_t length;
    uint8_t expected[OSL_TITLE_EXIT_PATCH_BYTES];
    uint8_t bytes[OSL_TITLE_EXIT_PATCH_BYTES];
} OslTitleExitPatch;

/* Every change of one game image, built before anything is written: in-place patches, and the stub bytes that go at
 * the stub offset. */
typedef struct {
    OslTitleExitPatch patches[OSL_TITLE_EXIT_MAX_PATCHES];
    size_t count;
    unsigned char stub[OSL_TITLE_EXIT_PLAN_STUB_BYTES];
    size_t stub_used;
} OslTitleExitPlan;

/* The code signatures the sites are found by; -1 matches any byte. */
typedef struct {
    const char *name;
    const short *bytes;
    size_t count;
} OslTitleExitSignature;

const OslTitleExitSignature *osl_title_exit_signatures(size_t *count);

/* Finds each menu site once in the image (code signatures) and plans the changes; stubs call exit_request. Returns 0
 * and a message in `error` when a site is missing or ambiguous, or its surroundings differ from what was expected. */
int osl_title_exit_plan(const unsigned char *image, uint64_t image_size, uint64_t stub_offset, uint64_t exit_request,
                        OslTitleExitPlan *plan, char *error, size_t error_size);

/* Checks a plan against the image and its stub space: patches inside the image, holding their expected bytes, not
 * overlapping each other or the stub space; the stub space unused and big enough; rel32 jumps in range. */
int osl_title_exit_validate(const OslTitleExitPlan *plan, const unsigned char *image, uint64_t image_size,
                            uint64_t stub_offset, size_t stub_bytes, char *error, size_t error_size);

/* Plans, validates and then writes; writes nothing and returns 0 with a message on any failure. The stub space
 * (stub_bytes after stub_offset) must be inside the image buffer and executable once written. */
int osl_apply_title_menu_exit(unsigned char *image, uint64_t image_size, uint64_t stub_offset, size_t stub_bytes,
                              uint64_t exit_request, char *error, size_t error_size);

/* The same changes for the translated game, which never executes the image's code: switchable byte patches and site
 * hooks listed to the translator, and the Refined row variants, which are data the host writes into the image. */
typedef struct {
    uint64_t from, at; /* an instruction start at or before `at`, and the bytes to change */
    uint8_t size;
    uint8_t expected[4], replacement[4];
} OslTitleExitBytes;

enum {
    OSL_TITLE_EXIT_REFINED_RESULT,
    OSL_TITLE_EXIT_REFINED_MODE,
    OSL_TITLE_EXIT_CLASSIC_CONFIRM,
    OSL_TITLE_EXIT_CLASSIC_ROW_A,
    OSL_TITLE_EXIT_CLASSIC_ROW_B,
    OSL_TITLE_EXIT_CLASSIC_ROW_C,
    OSL_TITLE_EXIT_HOOKS
};

enum { OSL_TITLE_EXIT_MAX_BYTES = 8, OSL_TITLE_EXIT_ROWS_BYTES = 20 };

typedef struct {
    uint64_t at;
    uint8_t size;
    uint8_t expected[8];
    uint64_t target; /* where the hook leaves for; 0 when it does not leave (or skips the instruction) */
    int32_t rows[4]; /* the Classic lookups: what each row loads */
} OslTitleExitHook;

typedef struct {
    OslTitleExitBytes bytes[OSL_TITLE_EXIT_MAX_BYTES];
    size_t byte_count;
    OslTitleExitHook hooks[OSL_TITLE_EXIT_HOOKS]; /* indexed by kind */
    size_t hook_count;
    uint64_t rows_at;
    uint8_t rows[OSL_TITLE_EXIT_ROWS_BYTES];
} OslTitleExitTranslated;

/* Finds the sites and describes the changes, writing nothing to the image. Returns 0 and a message in `error`. */
int osl_title_exit_translated(const unsigned char *image, uint64_t image_size, OslTitleExitTranslated *out, char *error,
                              size_t error_size);

/* The host's clean shutdown, called by the request below. */
void osl_title_menu_exit_set_host(void (*host)(void));

/* From guest code (System V): ends the process through the host's clean shutdown, once. */
__attribute__((sysv_abi)) void osl_title_menu_exit_request(void);

/* For tests: allows one more request. */
void osl_title_menu_exit_rearm(void);

#ifdef __cplusplus
}
#endif

#endif
