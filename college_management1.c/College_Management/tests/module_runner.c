#include "module_test.h"

typedef Status (*ModuleTest)(Db *, int *);

static ModuleTest suites[21] = {
    test_s21, test_s22, test_s23, test_s24, test_s25,
    test_s26, test_s27, test_s28, test_s29, test_s30,
    test_s31, test_s32, test_s33, test_s34, test_s35,
    test_s36, test_s37, test_s38, test_s39, test_s40,
    test_s41
};

Status module_tests(Db *d, int module)
{
    if (module && (module < 1 || module > 21))
        return INVALID;

    int total = 0, modules = 0;

    for (int i = 1; i <= 21; i++) {
        if (module && module != i)
            continue;

        int passed = 0;
        Status s = suites[i - 1](d, &passed);

        if (s != OK) {
            fprintf(stderr, "FAIL module %d after %d checks\n", i, passed);
            return s;
        }

        printf("PASS module %d: %d checks\n", i, passed);
        total += passed;
        modules++;
    }

    printf("Module suite: %d of %d requested modules passed; %d checks.\n",
           modules, module ? 1 : 21, total);
    return OK;
}
