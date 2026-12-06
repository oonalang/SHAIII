#include "../src/main/jni/Security/PanelTransport.h"
#include <openssl/rand.h>
#include <cassert>
#include <cstdio>
int main(int argc,char** argv) {
    using namespace license;
    assert(std::string(panelEndpoint)=="https://ethnir.x10.mx/connect.php");
    assert(ParsePanelResponse(200,R"({"status":true,"data":{"payload":"v2|fixture","sig":"fixture"}})").failure==Failure::None);
    for(const auto* body:{"<html>blocked</html>","{}",R"({"status":"true"})",R"({"status":true,"data":{"token":"old-format"}})",R"({"status":true,"data":{"payload":42,"sig":"x"}})"})
        assert(ParsePanelResponse(200,body).failure==Failure::Rejected);
    assert(ParsePanelResponse(403,R"({"status":false,"reason":"Access key expired"})").error=="Access key expired");
    assert(ParsePanelResponse(426,R"({"status":false,"reason":"Client update required"})").error=="Client update required");
    const auto missing=ParsePanelResponse(404,"<html>Not Found</html>");
    assert(missing.failure==Failure::Transient && missing.payload.empty() && missing.signature.empty());
    assert(missing.error.find("login endpoint was not found (HTTP 404)")!=std::string::npos);
    assert(ParsePanelResponse(410,"gone").failure==Failure::Transient);
    assert(ParsePanelResponse(302,"redirect").failure==Failure::Transient);
    assert(ParsePanelResponse(404,R"({"status":false,"reason":"Access key rejected"})").failure==Failure::Rejected);
    assert(ParsePanelResponse(404,R"({"status":false,"reason":"Access key rejected"})").error=="Access key rejected");
    assert(ParsePanelResponse(503,"unavailable").failure==Failure::Transient);
    assert(ParsePanelResponse(429,"rate limit").failure==Failure::Transient);
    assert(ParsePanelResponse(200,std::string(16385,'x')).failure==Failure::Rejected);
    assert(FetchPanel({}).failure==Failure::Rejected);
    if(argc==2 && std::string(argv[1])=="--live-invalid-key") {
        unsigned char bytes[32];assert(RAND_bytes(bytes,sizeof(bytes))==1);
        constexpr char hex[]="0123456789abcdef";std::string nonce;
        for(auto byte:bytes) {nonce+=hex[byte>>4];nonce+=hex[byte&15];}
        Request request{"shai-invalid-protocol-check-"+nonce,"protocol-check-0001",nonce,0,0,0};
        const auto response=FetchPanel(request);
        if(response.failure!=Failure::Rejected || response.error!="Access key rejected")
            std::fprintf(stderr,"Panel probe failed (%d): %s\n",static_cast<int>(response.failure),response.error.c_str());
        assert(response.failure==Failure::Rejected && response.error=="Access key rejected");
        std::puts("Live SHAI panel: HTTPS v2 request accepted; deliberately invalid key rejected with panel JSON; no user key or device binding used");
    }
    std::puts("Panel transport: correct endpoint, signed-v2 format, actionable rejection, missing/redirected route handling and response limits passed");
}
