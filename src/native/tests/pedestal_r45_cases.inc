void r45LateralCase() {
    auto target=setup(2,6,{.22,-10,169.33});values[0x0c00005a]=2;
    const auto actor=read<uintptr_t>(worker(6)+0x9c);write<float>(actor+0x5c,5);write<float>(actor+0x64,5);
    position(playerActor(),{-8.50,-10,170.05});refreshTargetZone(target,worker(6),1);armPedestal(target,true);
    auto contact=target;
    check(pedestalContactZone(contact) && contact.zone.worker==6,
        "production contact builder preserves worker identity");
    OwnedNavTarget copied;check(captureOwnedNavTarget(target,copied),"copy drift replay pedestal");NavLeg leg;leg.target=copied.native;
    check(pedestalWalkLeg(leg,playerPosition()),"r41 pose latches contact");
    pedestalWalkLeg(leg,playerPosition());
    check(leg.goal.x>playerPosition().x && std::abs(leg.goal.z-playerPosition().z)<.01,
        "r41 lateral offset .72 stays inward within the stable contact band");
    // Feed a later centred pose, then the native on-side touch.
    position(playerActor(),{-8.50,-10,169.65});
    position(playerActor(),{-6.77,-10,169.65});disable(6,4,0x274b);
    check(read<uint16_t>(address(0xf27080))==0x2000,"corrected r41 approach reaches owned east contact");
    cancelPedestal();frame(0);
}
