void arrivalTicketOwnershipCases() {
    begin();leg.arrivalTicket=77;startAutoWalk();
    check(autoWalkActive() && navDrivingArrivalTicket==77,"engaged walk publishes its route ticket");
    autoWalkPlayerInput(VK_DOWN);updateAutoWalk();
    check(!autoWalkActive() && navDrivingArrivalTicket==0,"player-input stop retires ticket without a verdict");

    begin();leg.arrivalTicket=78;leg.arrived=false;leg.target.zone.valid=leg.target.zone.talk=true;
    leg.target.zone.range=20;leg.target.zone.center={0,0,20};navArrivalResult=0;startAutoWalk();
    // Only a walk already driving this leg can confirm arrival.
    leg.arrived=true;
    updateAutoWalk();updateAutoWalk();
    check(!autoWalkActive() && navArrivalResult==157 && navDrivingArrivalTicket==78,
        "native verdict retains the driven ticket until worker reads it");

    begin();leg.arrivalTicket=79;known=false;startAutoWalk();
    check(!autoWalkActive() && navDrivingArrivalTicket!=79,"refused walk never claims replacement route ticket");
    stopAutoWalk();
}
