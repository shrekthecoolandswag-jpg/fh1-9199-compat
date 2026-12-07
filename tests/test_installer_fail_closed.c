#include "fh1_compat_installer.h"

#include <assert.h>

int main(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_STATUS status = FH1BuildXamShimInstallPlan(
        0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, &plan);
    assert(status == FH1_INSTALL_PROVISIONAL_MANIFEST);
    return 0;
}
