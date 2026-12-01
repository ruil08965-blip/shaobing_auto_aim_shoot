#include <cstdio>
#include <initializer_list>
#include "MvCameraControl.h"
int main(int argc, char **) {
  MV_CC_DEVICE_INFO_LIST devices{};
  if (MV_CC_EnumDevices(MV_USB_DEVICE, &devices) != MV_OK || !devices.nDeviceNum) return 1;
  void *handle = nullptr;
  if (MV_CC_CreateHandle(&handle, devices.pDeviceInfo[0]) != MV_OK) return 2;
  const auto opened = MV_CC_OpenDevice(handle);
  if (opened != MV_OK) { std::printf("open=0x%x\n", opened); MV_CC_DestroyHandle(handle); return 3; }
  for (const char *key : {"Width", "Height", "WidthMax", "HeightMax", "OffsetX", "OffsetY", "BinningHorizontal", "BinningVertical", "DecimationHorizontal", "DecimationVertical", "DeviceLinkThroughputLimit"}) {
    MVCC_INTVALUE value{};
    const auto status = MV_CC_GetIntValue(handle, key, &value);
    std::printf("int %s status=0x%x current=%u min=%u max=%u inc=%u\n", key, status, value.nCurValue, value.nMin, value.nMax, value.nInc);
  }
  for (const char *key : {"AcquisitionFrameRate", "ResultingFrameRate", "ExposureTime", "Gain"}) {
    MVCC_FLOATVALUE value{};
    const auto status = MV_CC_GetFloatValue(handle, key, &value);
    std::printf("float %s status=0x%x current=%.6f min=%.6f max=%.6f\n", key, status, value.fCurValue, value.fMin, value.fMax);
  }
  for (const char *key : {"AcquisitionFrameRateEnable", "DeviceLinkThroughputLimitMode"}) {
    bool value=false;
    const auto status=MV_CC_GetBoolValue(handle,key,&value);
    std::printf("bool %s status=0x%x value=%d\n",key,status,value);
  }
  for (const char *key : {"PixelFormat", "TriggerMode", "ExposureAuto", "GainAuto"}) {
    MVCC_ENUMVALUE value{};
    const auto status=MV_CC_GetEnumValue(handle,key,&value);
    std::printf("enum %s status=0x%x value=0x%x\n",key,status,value.nCurValue);
  }
  if (argc > 1) {
    const auto set = [&](const char *key, unsigned int value) {
      const auto status = MV_CC_SetIntValue(handle,key,value);
      std::printf("SET %s=%u status=0x%x\n",key,value,status);
      return status == MV_OK;
    };
    const bool configured = set("Width",1280) && set("Height",720) &&
                            set("OffsetX",80) && set("OffsetY",180);
    const auto rate_status=MV_CC_SetBoolValue(handle,"AcquisitionFrameRateEnable",false);
    std::printf("disable_rate_limit=0x%x configured=%d\n",rate_status,configured);
    MVCC_FLOATVALUE resulting{};
    MV_CC_GetFloatValue(handle,"ResultingFrameRate",&resulting);
    std::printf("720p resulting_rate=%g\n",resulting.fCurValue);
    if(configured && rate_status == MV_OK && MV_CC_StartGrabbing(handle)==MV_OK) {
      for(int i=0;i<5;++i){
        MV_FRAME_OUT frame{};
        const auto status=MV_CC_GetImageBuffer(handle,&frame,1000);
        if(status==MV_OK) {
          std::printf("frame width=%u height=%u bytes=%u\n",frame.stFrameInfo.nWidth,frame.stFrameInfo.nHeight,frame.stFrameInfo.nFrameLen);
          MV_CC_FreeImageBuffer(handle,&frame);
        } else std::printf("frame_error=0x%x\n",status);
      }
      MV_CC_StopGrabbing(handle);
    }
    set("OffsetX",0);set("OffsetY",0);set("Width",1440);set("Height",1080);
    MV_CC_SetFloatValue(handle,"AcquisitionFrameRate",60.0);
    MV_CC_SetBoolValue(handle,"AcquisitionFrameRateEnable",true);
    std::puts("restored original full-frame/60fps settings");
  }
  MV_CC_CloseDevice(handle); MV_CC_DestroyHandle(handle);
}
