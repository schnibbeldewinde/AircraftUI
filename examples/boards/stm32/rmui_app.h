// Called from the main.c that CubeMX generates.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
void rmui_setup(void);   // after all MX_..._Init()
void rmui_loop(void);    // in the endless loop
#ifdef __cplusplus
}
#endif
