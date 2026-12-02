#ifndef ICX360_TEST_XSDK_GPU_H
#define ICX360_TEST_XSDK_GPU_H
#include <stdint.h>
typedef int32_t NTSTATUS;
#define NT_SUCCESS(status) ((status) >= 0)
NTSTATUS xsdk_gpu_open(void);
NTSTATUS xsdk_gpu_close(void);
void xsdk_gpu_resolve(uint32_t front_buffer, uint32_t width, uint32_t height, uint32_t clear_argb);
#endif
