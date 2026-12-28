#include "support/system_plugin_host.h"
#include "check.h"

int main(void)
{
    prepare_system_plugin();
    CHECK(system_command("$PING=abc") == Status_OK);
    CHECK(plugin_calls == 1 && strcmp(plugin_args, "abc") == 0);
    CHECK(system_command("$ECHO") == Status_InvalidStatement);
    CHECK(plugin_calls == 1);
    CHECK(system_command("$PING") == Status_OK);
    CHECK(plugin_calls == 2);
    return EXIT_SUCCESS;
}
