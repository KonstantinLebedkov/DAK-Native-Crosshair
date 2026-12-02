#include <MinHook.h>
extern "C" __declspec(dllexport) int Install(void* target,void* detour,void** prior){
 auto status=MH_Initialize();if(status!=MH_OK&&status!=MH_ERROR_ALREADY_INITIALIZED)return int(status);
 status=MH_CreateHook(target,detour,prior);return int(status==MH_OK?MH_EnableHook(target):status);
}
extern "C" __declspec(dllexport) int Remove(void* target){auto status=MH_DisableHook(target);return int(status==MH_OK?MH_RemoveHook(target):status);}
