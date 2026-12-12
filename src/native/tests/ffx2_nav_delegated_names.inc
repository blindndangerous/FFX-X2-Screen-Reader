    // A Talk entry delegates to a local helper which owns the message/open pair.
    // Synthetic identity and offsets deliberately differ from retail Shinra.
    {
        const auto chunk=ptr(Chunk),helper=chunk+0x180,body=code+0x100;
        put(chunk+0x38+4*3,0x180u);put(helper,uint8_t{4});
        put(helper+8,uint16_t{7});put(helper+0x20,0x380u);
        put(chunk+0x380+4*6,0x100u);
        const uint8_t handoff[]={0xae,1,0,0xae,3,0,0xae,6,0,0x36,0x3c};
        std::memcpy(reinterpret_cast<void*>(code),handoff,sizeof handoff);
        std::memcpy(reinterpret_cast<void*>(body),message,sizeof message);
        command(VK_OEM_3);
        check(spoken.find(L"Lian,")!=spoken.npos,"delegated Talk uses helper's first opened speaker heading");
        put(chunk+0x38+4*4,0x1c0u);put(chunk+0x1c0,uint8_t{4});
        put(chunk+0x1c8,uint16_t{7});put(chunk+0x1e0,0x3a0u);put(chunk+0x3a0+24,0x200u);
        put(code+0x200,uint8_t{0x3c});put(code+4,uint16_t{4});
        std::memcpy(reinterpret_cast<void*>(code+10),handoff,sizeof handoff);command(VK_OEM_3);
        check(spoken.find(L"Lian,")!=spoken.npos,"an empty helper does not hide a later literal subroutine call");
        std::memcpy(reinterpret_cast<void*>(code),handoff,sizeof handoff);
        put(helper+4,uint16_t{2});put(helper+0x18,0x3c0u);
        put(chunk+0x3c0,0u);put(chunk+0x3c4,0u);
        put(body,uint8_t{0xad});put(body+3,uint8_t{0xad});put(body+4,uint16_t{1});
        command(VK_OEM_3);
        check(spoken.find(L"Lian,")!=spoken.npos,"delegated message resolves its own worker constant pool");
        std::memcpy(reinterpret_cast<void*>(body),handoff,sizeof handoff);command(VK_OEM_3);
        check(spoken.find(L"Person 1,")!=spoken.npos,"delegation loop cannot assign a speaker");
        std::memcpy(reinterpret_cast<void*>(body),message,sizeof message);
        put(code+4,uint16_t{13});command(VK_OEM_3);
        check(spoken.find(L"Person 1,")!=spoken.npos,"invalid local worker cannot assign a speaker");
        put(code+4,uint16_t{3});put(code+7,uint16_t{7});command(VK_OEM_3);
        check(spoken.find(L"Person 1,")!=spoken.npos,"invalid delegated entry cannot assign a speaker");
        put(code+7,uint16_t{6});put(chunk+0x380+4*6,5931u);command(VK_OEM_3);
        check(spoken.find(L"Person 1,")!=spoken.npos,"delegated PC outside bytecode rejected");
        put(chunk+0x380+4*6,0x100u);
        put(code,uint8_t{0xb0});command(VK_OEM_3);
        check(spoken.find(L"Person 1,")!=spoken.npos,"computed delegation does not supply an identity");
        // Five distinct local helpers exceed the four-handoff budget.
        std::memcpy(reinterpret_cast<void*>(code),handoff,sizeof handoff);
        for(unsigned i=0;i<5;++i) {
            const unsigned h=0x800+0x40*i,entries=0xa00+0x20*i,pc=0x800+0x40*i;
            put(chunk+0x38+4*(3+i),h);put(chunk+h,uint8_t{4});
            put(chunk+h+8,uint16_t{7});put(chunk+h+0x20,entries);put(chunk+entries+24,pc);
            std::memcpy(reinterpret_cast<void*>(code+pc),handoff,sizeof handoff);
            put(code+pc+4,static_cast<uint16_t>(4+i));
        }
        std::memcpy(reinterpret_cast<void*>(code+0x900),message,sizeof message);command(VK_OEM_3);
        check(spoken.find(L"Person 1,")!=spoken.npos,"over-depth delegation remains unnamed");
        std::memcpy(reinterpret_cast<void*>(code+0x8c0),message,sizeof message);command(VK_OEM_3);
        check(spoken.find(L"Lian,")!=spoken.npos,"four bounded handoffs reach the first speaker");
        std::memset(reinterpret_cast<void*>(code),0,512);
        std::memcpy(reinterpret_cast<void*>(code),message,sizeof message);
    }
    // Retail hiku2900 worker 6 entry 2 (0x6699) and worker 13 entry 6 (0x96cc).
    // Keep script bytes exact; memory layout and message text remain fixture-owned.
    {
        const auto chunk=ptr(Chunk),helper=chunk+0x180,body=code+0x100;
        put(chunk+0x34,uint16_t{15});put(chunk+0x38+4*13,0x180u);
        put(helper,uint8_t{4});put(helper+8,uint16_t{14});put(helper+0x20,0x380u);
        put(chunk+0x380+4*6,0x100u);
        const uint8_t entry[]={0xd8,0x5e,0x00,0xae,0x01,0x00,0xae,0x0d,0x00,0xae,0x06,0x00,0x36,0x25,0x3c};
        const uint8_t helperBytes[]={
            0xae,0x00,0x00,0xd8,0x9b,0x50,0xae,0x06,0x00,0xae,0x01,0x00,0xd8,0x57,0x50,
            0xae,0x01,0x00,0xae,0x0e,0x00,0xae,0x0e,0x00,0x36,0x25,0xae,0x00,0x00,0xae,
            0x00,0x01,0xae,0xc0,0x01,0xae,0x04,0x00,0xd8,0x65,0x00,0xae,0x00,0x00,0xae,
            0x01,0x00,0xd8,0x66,0x00,0xae,0x00,0x00,0xae,0x04,0x00,0xd8,0x64,0x00,0xae,
            0x00,0x00,0xae,0x05,0x04,0xd8,0x9d,0x00,0xae,0x00,0x00,0xae,0x00,0x00,0xd8,0x6a,0x00};
        std::memcpy(reinterpret_cast<void*>(code),entry,sizeof entry);
        std::memcpy(reinterpret_cast<void*>(body),helperBytes,sizeof helperBytes);
        put(body+sizeof helperBytes,uint8_t{0x3c});
        put(messages,40u);put(messages+32,64u);writeText(messages+40,"Sera",3);
        put(messages+64,uint8_t{0x19});put(messages+65,uint8_t{0x30});put(messages+66,uint8_t{3});
        command(VK_OEM_3);
        check(spoken.find(L"Lian,")!=spoken.npos,"retail prologue and helper select message 4 before nested delegation");
        std::memcpy(reinterpret_cast<void*>(code),message,sizeof message-1);
        std::memcpy(reinterpret_cast<void*>(code+sizeof message-1),entry,sizeof entry);
        command(VK_OEM_3);
        check(spoken.find(L"Sera,")!=spoken.npos,"direct message keeps precedence over a later delegated message");
        std::memset(reinterpret_cast<void*>(code),0,512);
        std::memcpy(reinterpret_cast<void*>(code),message,sizeof message);
        put(chunk+0x34,uint16_t{13});put(messages,8u);
        put(messages+8,uint8_t{0x19});put(messages+9,uint8_t{0x30});put(messages+10,uint8_t{3});
    }
