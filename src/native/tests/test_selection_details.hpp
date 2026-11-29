#pragma once
// FFX-2 reader fixtures that do not link selection_details.cpp. The stub keeps
// the real order (line, then help when Autodetail is on) in one spoken string
// so existing expectations stay whole, and records the help kept for I.
#include "../selection_details.hpp"
#include "../runtime.hpp"
#include <string>

namespace ffx {
inline bool fixtureAutoDetail=true;
inline std::wstring fixtureDetail;
inline unsigned fixtureDetailSerial=0;
SelectionDetailToken beginSelectionDetail() { return {generation(),++fixtureDetailSerial}; }
bool emitSelectionOwned(std::wstring stubLine,std::wstring stubDetail,SelectionDetailToken,const speechq::Header& stubHeader,
    const char* stubProducer,bool stubForced) {
    fixtureDetail=stubDetail;
    if((stubForced || fixtureAutoDetail) && !stubDetail.empty()) stubLine+=L". "+stubDetail;
    return speechq::emitOwned(std::move(stubLine),stubHeader,stubProducer,false,true);
}
}
