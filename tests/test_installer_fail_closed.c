#include "fh1_compat_installer.h"

#include <assert.h>

int main(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_STATUS status = FH1BuildXamShimInstallPlan(
        0, 0, 0, 0, 0, 0, 0, 0,
        1, 0, &plan);
    assert(status == FH1_INSTALL_PROVISIONAL_MANIFEST);
    /* Even a caller claiming an exact manifest cannot enable installation
     * while the source-level verification gate remains closed. */
    status = FH1BuildXamShimInstallPlan(
        0, 0, 0, 0, 0, 0, 0, 0, 1, 0, &plan);
    assert(status == FH1_INSTALL_PROVISIONAL_MANIFEST);

    /* Direct apply must fail closed even with a non-null empty plan. */
    FH1_INSTALL_RESULT result = FH1ApplyXamShimInstallPlan(
        0, 0, &plan, 0, 0);
    assert(result.status == FH1_INSTALL_PROVISIONAL_MANIFEST);
    return 0;
}
