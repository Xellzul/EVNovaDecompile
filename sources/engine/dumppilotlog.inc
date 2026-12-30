/* DumpPilotLog's body: the function is in loaddata.c on Windows, in loadintfres.c on the mac */
#define YesNo(flag)             ((flag) != 0 ? "yes" : "no")
#define ResourceIDOrNone(index) ((index) == -1 ? -1 : (index) + kFirstResourceID)
{
    FILE *log;
    DateTimeRec dtr;
    char name[255];
    short i;
    short mi;
    short found;
#if TARGET_OS_MAC
    char *dir;
    char *path;
#if NOVA_VER > 10008
    uint32_t contribute[2];
#endif
#endif

    log = NULL;
    if (!IS_REGISTERED())
        return;

#if NOVA_VER > 10010
    if (novaSupportFolder != NULL) {
        dir = malloc(512);
        FSRefMakePath(novaSupportFolder, (UInt8 *)dir, 512);
        path = malloc(strlen(dir) + 1 + strlen("pilotlog.txt")); /* BUG: no room for the NUL */
        sprintf(path, "%s/%s", dir, "pilotlog.txt");
        free(dir);
    }
    /* BUG: path is never set when there is no support folder */
    log = fopen(path, "r");
    if (log == NULL) {
        if (path != NULL)
            free(path);
        return;
    }
    fclose(log);
    log = fopen(path, "w");
    if (path != NULL)
        free(path);
    if (log == NULL)
        return;
#else
    log = fopen("pilotlog.txt", "r");
    if (log == NULL)
        return;
    fclose(log);
    log = fopen("pilotlog.txt", "w");
    if (log == NULL)
        return;
#endif

    fprintf(log, "EV Nova pilot data dump\n\n");
    GetTime(&dtr);
    fprintf(log, "Output on %i/%i/%i at ", dtr.month, dtr.day, dtr.year);
    if (dtr.hour < 12)
        fprintf(log, "%i:%02i AM", dtr.hour, dtr.minute);
    else if (dtr.hour == 12)
        fprintf(log, "%i:%02i PM", dtr.hour, dtr.minute);
    else
        fprintf(log, "%i:%02i PM", dtr.hour - 12, dtr.minute);
    fprintf(log, "\n\n");
#if NOVA_VER > 10004
    fprintf(log, "Game version:      %s", kGameVersion);
    fprintf(log, "\n\n");

    fprintf(log, "Plugins loaded:\n");
#if TARGET_OS_MAC && NOVA_VER <= 10010
    if (CountEVPlugins(gARef, "\pNova Plug-Ins", kPlugInFileType, log) == 0)
#elif TARGET_OS_MAC
    if (CountEVPlugins(pluginsFolder, kPlugInFileType) == 0)
#elif NOVA_VER <= 10006
    if (CountEVPlugins("9:Nova Plug-Ins", "rez") == 0)
#else
    if (CountEVPlugins("Nova Plug-Ins", ".rez", log) == 0)
#endif
        fprintf(log, "  none\n");
    fprintf(log, "\n");
#endif

    pstrcpy((StringPtr)name, playerName);
    PtoCstr((StringPtr)name);
    fprintf(log, "Pilot name:        %s\n", name);
    pstrcpy((StringPtr)name, playerNickname);
    PtoCstr((StringPtr)name);
    fprintf(log, "Pilot nickname:    %s\n", name);
    fprintf(log, "Pilot gender:      %s\n", playerGender != 0 ? "male" : "female");
    fprintf(log, "Strict play:       %s\n", YesNo(strictPlay));
    fprintf(log, "Seen intro screen: %s\n", YesNo(seenIntroScreen));

    pstrcpy((StringPtr)name, shipName);
    PtoCstr((StringPtr)name);
    fprintf(log, "Ship name:         %s\n", name);

    pstrcpy((StringPtr)name, shipClass[shipData->type].name);
    PtoCstr((StringPtr)name);
    fprintf(log, "Ship type:         %s (%i)\n", name, shipData->type + kFirstResourceID);

    pstrcpy((StringPtr)name, systemData[shipData->curSystem].name);
    PtoCstr((StringPtr)name);
    fprintf(log, "Current system:    %s (%i)\n", name, shipData->curSystem + kFirstResourceID);

    fprintf(log, "Legal status:      %i (in system %i)\n",
            playerRecord[shipData->curSystem], shipData->curSystem + kFirstResourceID);

    fprintf(log, "Game date:         %i/%i/%i\n",
            gameTime.month, gameTime.day, gameTime.year);

    fprintf(log, "Fuel:              %0.2f\n", shipData->fuel);
    fprintf(log, "Cash:              %i\n", shipData->credits);
    fprintf(log, "Kills:             %i\n", playerKills);

    fprintf(log, "\nCurrent cargo:\n");
    found = 0;
    for (i = 0; i < kFirstJunkItem; i++) {
        if (shipData->cargo[i] > 0) {
            fprintf(log, "  commodity %i: %i\n", i, shipData->cargo[i]);
            found++;
        }
    }
    for (i = 0; i < kMaxJunks; i++) {
        if (junkData[i].held > 0) {
            fprintf(log, "  junk type %i: %i\n", i + kFirstResourceID, junkData[i].held);
            found++;
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

    fprintf(log, "\nActive missions:\n");
    found = 0;
    for (mi = 0; mi < kMaxActiveMissions; mi++) {
        if (currentMissionObjectives[mi].active != 0) {
            found++;
            pstrcpy((StringPtr)name, (unsigned char *)currentMissions[mi].name);
            PtoCstr((StringPtr)name);
            fprintf(log, "  %s (%i):\n", name, currentMissions[mi].misnIndex + kFirstResourceID);
            fprintf(log, "    travelObjComplete:        %s\n", YesNo(currentMissionObjectives[mi].travelObjComplete));
            fprintf(log, "    shipObjComplete:          %s\n", YesNo(currentMissionObjectives[mi].shipObjComplete));
            fprintf(log, "    missionFailed:            %s\n", YesNo(currentMissionObjectives[mi].missionFailed));
#if NOVA_VER > 10004
            fprintf(log, "    flags:                    %04X\n", currentMissions[mi].flags);
            fprintf(log, "    flags2:                   %04X\n", currentMissions[mi].flags2);
#endif
            fprintf(log, "    canAbort:                 %s\n", YesNo(currentMissions[mi].canAbort));
            fprintf(log, "    timeLeft:                 %i\n", currentMissions[mi].timeLeft);
            fprintf(log, "    destStellar:              %i\n", ResourceIDOrNone(currentMissions[mi].destStellar));
            fprintf(log, "    returnStellar:            %i\n", ResourceIDOrNone(currentMissions[mi].returnStellar));
            fprintf(log, "    initialShipCount:         %i\n", currentMissions[mi].initialShipCount);
            fprintf(log, "    specialShipCount:         %i\n", currentMissions[mi].specialShipCount);
            fprintf(log, "    specialShipDude:          %i\n", ResourceIDOrNone(currentMissions[mi].specialShipDude));
            fprintf(log, "    specialShipGoal:          %i\n", currentMissions[mi].specialShipGoal);
            fprintf(log, "    specialShipBehavior:      %i\n", currentMissions[mi].specialShipBehavior);
            fprintf(log, "    specialShipStart:         %i\n", currentMissions[mi].specialShipStart);
            fprintf(log, "    specialShipSyst:          %i\n", currentMissions[mi].specialShipSyst);
            fprintf(log, "    specialShipsKilled:       %i\n", currentMissions[mi].specialShipsKilled);
            fprintf(log, "    specialShipsBoarded:      %i\n", currentMissions[mi].specialShipsBoarded);
            fprintf(log, "    specialShipsDisabled:     %i\n", currentMissions[mi].specialShipsDisabled);
            fprintf(log, "    specialShipsJumpedIn:     %i\n", currentMissions[mi].specialShipsJumpedIn);
            fprintf(log, "    specialShipsJumpedOut:    %i\n", currentMissions[mi].specialShipsJumpedOut);
            fprintf(log, "    specialShipNameIndex:     %i\n", currentMissions[mi].specialShipNameIndex);
            fprintf(log, "    specialShipSubtitleIndex: %i\n", currentMissions[mi].specialShipSubtitleIndex);
            fprintf(log, "    specialShipPreselectType: %i\n", currentMissions[mi].specialShipPreselectType);
            fprintf(log, "    auxShipCount:             %i\n", currentMissions[mi].auxShipCount);
            fprintf(log, "    auxShipsLeft:             %i\n", currentMissions[mi].auxShipsLeft);
            fprintf(log, "    auxShipDude:              %i\n", ResourceIDOrNone(currentMissions[mi].auxShipDude));
            fprintf(log, "    auxShipSyst:              %i\n", currentMissions[mi].auxShipSyst);
            fprintf(log, "    cargoType:                %i\n", currentMissions[mi].cargoType);
            fprintf(log, "    cargoQty:                 %i\n", currentMissions[mi].cargoQty);
            fprintf(log, "    pickupMode:               %i\n", currentMissions[mi].pickupMode);
            fprintf(log, "    dropoffMode:              %i\n", currentMissions[mi].dropoffMode);
            fprintf(log, "    cargoLoaded:              %s\n", YesNo(currentMissions[mi].cargoLoaded));
#if NOVA_VER <= 10004
            fprintf(log, "    scanGovt:                 %i\n", ResourceIDOrNone(currentMissions[mi].scanMask));
#else
            fprintf(log, "    scanMask:                 %04X\n", currentMissions[mi].scanMask);
#endif
            fprintf(log, "    compGovt:                 %i\n", ResourceIDOrNone(currentMissions[mi].compGovt));
            fprintf(log, "    compReward:               %i\n", currentMissions[mi].compReward);
            fprintf(log, "    datePostIncrement:        %i\n", currentMissions[mi].datePostIncrement);
            fprintf(log, "    pay:                      %i\n", currentMissions[mi].pay);
            fprintf(log, "\n");
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

    fprintf(log, "\nMission bits currently set:\n");
    found = 0;
    for (i = 0; i < kMaxMissionBits; i++) {
        if (missionBit[i] != 0) {
            fprintf(log, "  b%i\n", i);
            found++;
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

#if TARGET_OS_MAC && NOVA_VER > 10008
    fprintf(log, "\nContribute bits:\n");
    GetPlayerContributeBits(&contribute[0], &contribute[1]);
    fprintf(log, "  0x%08X\n", contribute[0]);
    fprintf(log, "  0x%08X\n", contribute[1]);
#endif

    fprintf(log, "\nEscorts:\n");
    found = 0;
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].parentShip == 0) {
            found++;
            pstrcpy((StringPtr)name, shipClass[shipData[i].type].name);
            PtoCstr((StringPtr)name);
#if NOVA_VER <= 10000
            fprintf(log, "  %s (%i) - "); /* BUG: no arguments for the name and the number */
#else
            fprintf(log, "  %s (%i) - ", name, shipData[i].type + kFirstResourceID);
#endif
            if (shipData[i].aiType == kAITypeFighter)
                fprintf(log, "fighter");
            else if (shipData[i].specialMission != -1)
                fprintf(log, "mission escort");
            else if (shipData[i].hired != 0)
                fprintf(log, "hired");
            else
                fprintf(log, "captured");
            if (shipData[i].upgradeOnLanding != 0)
                fprintf(log, ", marked for upgrade");
            if (shipData[i].sellOnLanding != 0)
                fprintf(log, ", marked for sale");
            fprintf(log, "\n");
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

    fprintf(log, "\nItems currently owned:\n");
    found = 0;
    for (i = 0; i < kMaxOutfits; i++) {
        if (shipSystems[i] > 0) {
            pstrcpy((StringPtr)name, outfitSystem[i].name);
            PtoCstr((StringPtr)name);
            fprintf(log, "  %i %s (%i)\n", shipSystems[i], name, i + kFirstResourceID);
            found++;
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

    fprintf(log, "\nStellars currently dominated:\n");
    found = 0;
    for (i = 0; i < kMaxStellars; i++) {
        if (stellarData[i].prepared != 0 && stellarData[i].dominated != 0) {
            pstrcpy((StringPtr)name, (StringPtr)stellarData[i].name);
            PtoCstr((StringPtr)name);
            fprintf(log, "  %s (%i)\n", name, i + kFirstResourceID);
            found++;
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

    fprintf(log, "\nStellars currently destroyed:\n");
    found = 0;
    for (i = 0; i < kMaxStellars; i++) {
        if (stellarData[i].prepared != 0 && StellarIsDestroyed(&stellarData[i])) {
            pstrcpy((StringPtr)name, (StringPtr)stellarData[i].name);
            PtoCstr((StringPtr)name);
            fprintf(log, "  %s (%i)\n", name, i + kFirstResourceID);
            found++;
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

    fprintf(log, "\nActive ranks:\n");
    found = 0;
    for (i = 0; i < kMaxRanks; i++) {
        if (rankData[i].loaded != 0 && rankData[i].active != 0) {
            fprintf(log, "  %s (%i)\n", rankData[i].name, i + kFirstResourceID);
            found++;
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

    fprintf(log, "\nActive disasters:\n");
    found = 0;
    for (i = 0; i < kMaxDisasters; i++) {
        if (disasterData[i].loaded != 0 && disasterData[i].stellarID != -1) {
            pstrcpy((StringPtr)name, disasterData[i].name);
            PtoCstr((StringPtr)name);
            fprintf(log, "  %s (%i) on ", name, i + kFirstResourceID);
            pstrcpy((StringPtr)name, (StringPtr)stellarData[disasterData[i].stellarID].name);
            PtoCstr((StringPtr)name);
            fprintf(log, "%s (%i) - %i days left\n",
                    name, disasterData[i].stellarID + kFirstResourceID, disasterData[i].countdown);
            found++;
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

    fprintf(log, "\nActive cron events:\n");
    found = 0;
    for (i = 0; i < kMaxCrons; i++) {
        if (cronEvent[i].loaded != 0 && cronEvent[i].active != 0) {
            fprintf(log, "  %i - durationCounter: %i\tholdoffCounter: %i\n",
                    i + kFirstResourceID, cronEvent[i].durationCounter, cronEvent[i].holdoffCounter);
            found++;
        }
    }
    if (found == 0)
        fprintf(log, "  none\n");

    fprintf(log, "\n\n- end of log -\n");
    fflush(log);
    fclose(log);
}
