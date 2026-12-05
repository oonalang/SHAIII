#pragma once
#include "LicenseRuntime.h"
namespace license {
inline constexpr char panelEndpoint[]="https://test.mo.to/connect.php";
Response ParsePanelResponse(long status,const std::string& body);
Response FetchPanel(const Request& request);
}
