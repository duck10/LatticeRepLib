#include "run_command.h"

int main()
{
    // Example: run "sort", send it three lines, capture its stdout.
    Result r = run_command(
        "sort",
        {},                         // arguments
        "pear\napple\norange\n",    // child's stdin
        false);                     // false = return stdout in result

    if (r.exit_code != 0) {
        std::cerr << "Command failed, exit code " << r.exit_code << '\n';
        return r.exit_code;
    }

    std::cout << "Captured output:\n" << r.stdout_text;
}

