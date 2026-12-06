// VeyraPushFPS's own device identity: distinct from OBS's camera, Veyra's and PushFPS's ({71E63D77-...}), so all of
// them can be installed side by side and none ever replaces or removes another. Do not change across updates.
#pragma once
#include <guiddef.h>
inline constexpr GUID CLSID_Veyra_VirtualVideo={0x378eef90,0x886e,0x45e2,{0x9c,0x2c,0x17,0x62,0x46,0xa4,0xf8,0x9b}};
inline constexpr wchar_t VeyraCameraClsid[]=L"{378EEF90-886E-45E2-9C2C-176246A4F89B}";
inline constexpr wchar_t VeyraCameraName[]=L"VeyraPushFPS Virtual Camera";
