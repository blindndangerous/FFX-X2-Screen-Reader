#pragma once
#include "speech_domains.hpp"
namespace ffx {
struct SelectionDetailToken {unsigned epoch=0,serial=0;};
void installSelectionDetails(); // Bootstrap before native readers publish.
SelectionDetailToken currentSelectionDetailToken(); // Native copied view, no text ownership.
void appendSelectionDetailOwned(std::wstring,SelectionDetailToken); // Preparation only.
SelectionDetailToken beginSelectionDetail(); // Serialized native owner: POD only.
// Speech preparation owner only, for producer formatting from owned packets.
void emitSelectionDetailOwned(std::wstring,SelectionDetailToken,bool automatic,const speechq::Header&);
// Speech preparation owner only. Speaks a focused line, then keeps its help for I
// and speaks the help after the line only while Autodetail (or `automatic`) is on.
bool emitSelectionOwned(std::wstring line,std::wstring detail,SelectionDetailToken,const speechq::Header&,const char* producer,
    bool automatic=false);
}
