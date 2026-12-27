#include "cli/CLI.hpp"

int main(int argc, char* argv[]) {

#ifdef CENG_APP_BUNDLE
    char studio[] = "studio";
    char* app_arguments[] = {argv[0], studio};
    return ceng::run_cli(2, app_arguments);
#else
    return ceng::run_cli(argc, argv);
#endif
}