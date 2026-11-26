namespace {
void arenaCaptureFixtures() {
    const int oldAuto=setting(Setting::AutoDetail),oldPage=read<int>(address(0xd2a088));
    const auto oldFocus=read<uintptr_t>(address(0xd2a084));
    constexpr unsigned entries=0x2450000,buffer=0x2456000,result=0x2457100;
    constexpr unsigned focus=entries,title=entries+0x138,footer=title+0x138;
    constexpr unsigned badge=footer+0x138,neighbor=badge+0x138;
    set<uintptr_t>(0xd2a084,address(focus));set<uint16_t>(0xd2ca90+0xba,307);scene=11;
    auto font=[&](unsigned entry,int id,int x,int y,const char* text,unsigned parent=0x36f960) {
        set<uint8_t>(entry,0);set<int16_t>(entry+6,static_cast<int16_t>(y));set<int16_t>(entry+0x16,static_cast<int16_t>(id));
        if(text) encoded(buffer,text);
        Event e;e.rva=read<int>(address(0x8416b0))==8?0x4e52b0:0x4e52e0;
        e.parentRva=parent;e.edi=address(entry);e.epoch=generation();e.args[2]=address(buffer);e.args[3]=x;e.args[4]=y;
        for(const auto& listener:listeners[e.rva]) if(listener.leave) listener.leave(e);
    };
    auto draw=[&](const std::function<void()>& parts) {
        event(0x36f960,0,parts);
        ZeroMemory(reinterpret_cast<void*>(address(buffer)),4096);
        drainCopiedTextForTest();
    };
    for(int kind:{8,11}) {
        set<int>(0x8416b0,kind);set<int>(0xd2a088,0);setSetting(Setting::AutoDetail,0);
        set<int>(result,1);event(0x375df0,0);
        draw([&]{font(title,12,374,9,"Monster Arena");});
        expect(L"Monster Arena","title-only opening frame is spoken");
        auto area=[&]{font(focus,8,71,61,"Besaid");font(footer,40,145,383,"Confirm or exit");};
        draw(area);expect(L"Besaid","title-only frame retains pending focus");
        auto n=said.size();draw(area);check(said.size()==n,"idle Arena draw stays silent");
        check(readSelectionDetail(),"area footer can be reviewed");drainCopiedTextForTest();expect(L"Confirm or exit","manual footer survives buffer reuse");
        setSetting(Setting::AutoDetail,1);event(0x376220,address(result));draw(area);
        expect(L"Confirm or exit","Autodetail reads current footer");
        setSetting(Setting::AutoDetail,0);

        // mon_boku pages 18/19: name and numeric badge use distinct entries.
        auto row=[&](int page,int nameId,int y,const char* count,bool first) {
            set<int>(0xd2a088,page);set<int16_t>(focus+0x16,static_cast<int16_t>(nameId));
            const auto detail=page==18?"Select Up Down. Next Right. Exit X":"Select Up Down. Back Left. Exit X";
            draw([&]{
                font(title,12,412,20,"Monster Arena");
                font(footer,40,-100,383,"Hidden footer");
                font(neighbor,nameId+1,198,y+3,"8",0x36f580);
                font(neighbor,nameId+4,198,y+45,"9");
                if(first) font(badge,nameId+1,198,y+3,count);
                font(focus,nameId,108,y,"Unknown");
                if(!first) font(badge,nameId+1,198,y+3,count);
                font(footer,page==18?11:10,145,383,detail);
            });
        };
        n=said.size();row(18,1551,71,"0",true);
        check(said.size()==n+2 && said[n].first==L"Unknown, 0" && said.back().first==L"Select Up Down. Next Right. Exit X",
            "script transition to captured list speaks first row, zero and visible page-one footer");
        event(0x376220,address(result));row(18,1569,323,"10",false);
        expect(L"Unknown, 10","last row speaks only its submitted two-digit badge");
        n=said.size();event(0x376220,address(result),[&]{set<int>(0xd2a088,19);});row(19,1572,71,"1",true);
        check(said.size()==n+2 && said[n].first==L"Unknown, 1" && said.back().first==L"Select Up Down. Back Left. Exit X",
            "right speaks the second page's first badge and Back footer with Autodetail off");
        event(0x376220,address(result));row(19,1575,113,"0",false);
        expect(L"Unknown, 0","last row on page two");
        check(readSelectionDetail(),"page two footer can be reviewed");drainCopiedTextForTest();
        expect(L"Select Up Down. Back Left. Exit X","manual footer follows page and row");
        event(0x376220,address(result));
        draw([&]{
            font(focus,1575,108,113,"Unknown");
            const uint8_t controls[]={0x0b,0x41,0x0b,0x44,0};
            std::memcpy(reinterpret_cast<void*>(address(buffer)),controls,sizeof(controls));
            font(footer,10,145,383,nullptr);
        });
        CopiedControls bindings;prepareCopiedControlSnapshot(bindings);
        const auto names=copiedControlContext(bindings);
        check(readSelectionDetail(),"rendered native button glyphs remain reviewable");drainCopiedTextForTest();
        check(said.back().first==names.glyphs[0x41]+L" "+names.glyphs[0x44],
              "adjacent Up and Down button glyphs have an audible word boundary");
        setSetting(Setting::AutoDetail,1);n=said.size();row(18,1569,323,"2",false);
        check(said.size()==n+2 && said[n].first==L"Unknown, 2" && said.back().first==L"Select Up Down. Next Right. Exit X",
            "returning to page one announces its footer exactly once");
        event(0x376220,address(result));
        event(0x36f960,0,[&]{font(focus,1569,108,323,"Old focus");});
        n=said.size();resetSelectionDetail();drainCopiedTextForTest();check(said.size()==n,"retirement rejects queued focus");
        set<int>(result,2);event(0x376220,address(result));draw(area);check(said.size()==n,"closed list stays silent");
    }
    set<uint16_t>(0xd2ca90+0xba,35);event(0x375df0,0);auto n=said.size();
    draw([&]{font(focus,8,71,61,"Unrelated");});check(said.size()==n,"ordinary Help has its own producer");
    set<int>(0xd2a088,oldPage);set<uintptr_t>(0xd2a084,oldFocus);
    setSetting(Setting::AutoDetail,oldAuto);resetSelectionDetail();set<uint16_t>(0xd2ca90+0xba,0);set<int>(0x8416b0,0);scene=0;
    std::puts("PASS: Arena focused badge, both captured pages, drawn footers, title-only opening, manual review and close.");
}
}
