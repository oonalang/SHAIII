#pragma once
#include "LicenseRuntime.h"
namespace license {
inline constexpr char panelEndpoint[]="https://ethnir.x10.mx/connect.php";
Response ParsePanelResponse(long status,const std::string& body);
Response FetchPanel(const Request& request);
}
