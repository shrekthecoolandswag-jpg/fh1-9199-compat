#include "fh1_compat_installer.h"

#include <assert.h>

int main(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_STATUS status = FH1BuildXamShimInstallPlan(
        0, 0, 0, 0, 0, 0, 0, 0,
        1, 0, &plan);
    assert(status == FH1_INSTALL_PROVISIONAL_MANIFEST);\n    /* Even a caller claiming an exact manifest cannot enable installation\n     * while the source-level verification gate remains closed. */\n    status = FH1BuildXamShimInstallPlan(\n        0, 0, 0, 0, 0, 0, 0, 0, 1, 0, &plan);\n    assert(status == FH1_INSTALL_PROVISIONAL_MANIFEST);
    return 0;
}
