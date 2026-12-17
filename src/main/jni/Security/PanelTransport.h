#pragma once
#include "LicenseRuntime.h"
namespace license {
inline constexpr char panelEndpoint[]="https://shaii.x10.mx/connect";
Response ParsePanelResponse(long status,const std::string& body);
Response FetchPanel(const Request& request);
}
