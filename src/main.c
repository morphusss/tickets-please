#include "ui/ui.h"

int main(void) {
  if (!ui_init()) {
    return 1;
  }

  ui_run();
  ui_shutdown();
  return 0;
}
