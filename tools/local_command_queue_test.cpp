// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdexcept>
static void check(bool passed,const char *message) {
    if(!passed) throw std::runtime_error(message);
}
#include "local_command_queue_checks.h"

int main() {
    localCommandQueueChecks();
}
