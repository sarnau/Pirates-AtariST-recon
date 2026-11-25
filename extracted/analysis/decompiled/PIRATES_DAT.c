// ===== _start @ 00010000

/* Mark Williams C crt0 2.1.7 (CRTS0.O): the TOS entry; basepage at 4(SP). */

void _start(void *basepage)

{
  char cVar1;
  char **ppcVar2;
  int iVar3;
  char **unaff_D3;
  char **ppcVar4;
  char **ppcVar5;
  long lVar6;
  char *pcVar7;
  char *pcVar8;
  char *pcVar9;
  
  gEnvp = (char **)(*(long *)((long)basepage + 0x1c) + *(long *)((long)basepage + 0x18));
  pcVar8 = *(char **)((long)basepage + 0x2c);
  ppcVar2 = (char **)0x0;
  ppcVar5 = gEnvp;
  if (*pcVar8 != '\0') {
    *gEnvp = pcVar8;
    do {
      pcVar7 = pcVar8;
      ppcVar4 = ppcVar5;
      ppcVar5 = ppcVar4 + 1;
      pcVar9 = *ppcVar4;
      do {
        pcVar8 = pcVar9 + 1;
        cVar1 = *pcVar9;
        pcVar9 = pcVar8;
      } while (cVar1 != '\0');
      *ppcVar5 = pcVar8;
      if (*pcVar8 == '\0') goto LAB_00010064;
    } while ((((*pcVar7 != 'A') || (pcVar7[1] != 'R')) || (pcVar7[2] != 'G')) || (pcVar7[3] != 'V'))
    ;
    if ((pcVar7[4] == '=') && (pcVar7[5] != '\0')) {
      _iovector = pcVar7 + 5;
    }
    ppcVar2 = ppcVar4 + 2;
    *ppcVar5 = (char *)0x0;
    *ppcVar2 = pcVar8;
    ppcVar4 = ppcVar2;
    do {
      ppcVar5 = ppcVar4 + 1;
      pcVar8 = *ppcVar4;
      do {
        pcVar9 = pcVar8 + 1;
        cVar1 = *pcVar8;
        pcVar8 = pcVar9;
      } while (cVar1 != '\0');
      *ppcVar5 = pcVar9;
      ppcVar4 = ppcVar5;
    } while (*pcVar9 != '\0');
LAB_00010064:
    unaff_D3 = ppcVar2;
    if (ppcVar2 != (char **)0x0) goto LAB_0001009a;
  }
  ppcVar2 = ppcVar5 + 1;
  *ppcVar5 = (char *)0x0;
  *ppcVar2 = &_cmdname;
  ((char *)((long)basepage + 0x81))[(int)*(char *)((long)basepage + 0x80)] = '\0';
  ppcVar4 = ppcVar5 + 2;
  pcVar8 = (char *)((long)basepage + 0x81);
  while( true ) {
    pcVar9 = pcVar8;
    ppcVar5 = ppcVar4;
    if (*pcVar9 == '\0') break;
    pcVar8 = pcVar9 + 1;
    if (*pcVar9 != ' ') {
      ppcVar5 = ppcVar4 + 1;
      *ppcVar4 = pcVar9;
      do {
        pcVar8 = pcVar9;
        if (*pcVar8 == '\0') goto LAB_0001009a;
        pcVar9 = pcVar8 + 1;
      } while (*pcVar8 != ' ');
      *pcVar8 = '\0';
      ppcVar4 = ppcVar5;
      pcVar8 = pcVar8 + 1;
    }
  }
LAB_0001009a:
  ppcVar4 = ppcVar5 + 1;
  *ppcVar5 = (char *)0x0;
  lVar6 = _stksize + (long)ppcVar4;
  _stksize = (long)ppcVar4;
  *(long *)((long)basepage + 4) = lVar6;
  *(void **)(lVar6 + -4) = basepage;
  *(char ***)(lVar6 + -8) = gEnvp;
  *(char ***)(lVar6 + -0xc) = ppcVar2;
  *(int *)(lVar6 + -0xe) = (int)((long)ppcVar4 - (long)ppcVar2 >> 2) + -1;
  *(long *)(lVar6 + -0x12) = lVar6 - (long)basepage;
  *(void **)(lVar6 + -0x16) = basepage;
  *(undefined2 *)(lVar6 + -0x18) = 0;
  *(undefined2 *)(lVar6 + -0x1a) = 0x4a;
  Mshrink(*(short *)(lVar6 + -0x18),*(void **)(lVar6 + -0x16),*(long *)(lVar6 + -0x12));
  if (unaff_D3 == (char **)0x0) {
    *(undefined2 *)(lVar6 + -0x10) = 4;
    *(undefined2 *)(lVar6 + -0x12) = 2;
    *(undefined4 *)(lVar6 + -0x16) = 0x100e8;
    iVar3 = dup(*(int *)(lVar6 + -0x12));
    *(int *)(lVar6 + -0x12) = iVar3;
    *(undefined4 *)(lVar6 + -0x16) = 0x100f0;
    dup2(*(int *)(lVar6 + -0x12),*(int *)(lVar6 + -0x10));
    *(undefined2 *)(lVar6 + -0x10) = 2;
    *(undefined2 *)(lVar6 + -0x12) = 0;
    *(undefined4 *)(lVar6 + -0x16) = 0x100fe;
    iVar3 = dup(*(int *)(lVar6 + -0x12));
    *(int *)(lVar6 + -0x12) = iVar3;
    *(undefined4 *)(lVar6 + -0x16) = 0x10106;
    dup2(*(int *)(lVar6 + -0x12),*(int *)(lVar6 + -0x10));
  }
  *(undefined4 *)(lVar6 + -0x12) = 0x10110;
  iVar3 = main(*(int *)(lVar6 + -0xe),*(char ***)(lVar6 + -0xc),*(char ***)(lVar6 + -8));
  *(int *)(lVar6 + -6) = iVar3;
  *(undefined4 *)(lVar6 + -10) = 0x1011c;
  exit(*(int *)(lVar6 + -6));
  *(undefined2 *)(lVar6 + -8) = 0x4c;
                    /* WARNING: Subroutine does not return */
  Pterm(*(short *)(lVar6 + -6));
}


// ===== ShowTownArrival @ 00010122

/* The town is reached: logs the visit and marks the town known (not when
   a saved game is resumed), shows its details and its picture.
   [source: town.c]
   ---- analysis note:
   Named: logs the visit (event 1), marks the city known, ShowCityInfo and the town picture 0x5c (by
   sea) / 0x5d (overland) */

void ShowTownArrival(void)

{
  CityFlags CVar1;
  AnimId id;
  
  CVar1 = gCurrentCity->flags;
  VerifyLoaderVectors_B();
  if ((gGameFlags & GF_LOADED_GAME) == GF_NONE) {
    AddLogEntry(LOG_VISIT,gCurrentCityIndex);
    ClearScreen();
    gCurrentCity->flags = gCurrentCity->flags | CITY_KNOWN;
  }
  ShowCityInfo(gCurrentCity,176,2);
  if ((CVar1 & CITY_OVERLAND) == CITY_NONE) {
    id = ANIM_TOWN1;
  }
  else {
    id = ANIM_TOWN3;
  }
  DrawPicture(8,8,id);
  return;
}


// ===== LeaveTown @ 000101a6

/* Leaving town: (3 - morale) * crew / 15 men desert (never the last one),
   and in port a random prisoner may jump overboard.
   [source: town.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void LeaveTown(void)

{
  ulong uVar1;
  CaptainId *prisoner;
  ushort n;
  uint slot;
  
  n = (int)((3 - gParty.morale) * gParty.crew) / 0xf;
  if ((int)gParty.crew <= (int)n) {
    n = gParty.crew - 1;
  }
  if (1 < (int)n) {
    CrewLeaves(n);
    ShowCStrWindowFormatted(48,128,CSTR_ROLL_CALL_REVEALS_CREW,n);
    WaitClickToContinue(96,176);
  }
  uVar1 = XbiosRandom();
  slot = (uint)uVar1 & 7;
  prisoner = gPrisoners + (int)slot;
  if ((prisoner->rank != 0 || (prisoner->name != 0 || prisoner->nation != 0)) &&
     ((gPartyLocation & LOC_IN_PORT) != LOC_AT_SEA)) {
    ShowCStrWindowFormatted
              (48,128,CSTR_JUMPS_OVERBOARD_ESCAPES,(int)(char)gPrisoners[(int)slot] & 0x7f);
    WaitClickToContinue(96,176);
    prisoner = gPrisoners + (int)slot;
    prisoner->rank = 0;
    prisoner->pirate = 0;
    prisoner->nation = 0;
    prisoner->name = 0;
  }
  CheckCrewAndHold();
  return;
}


// ===== DividePlunder @ 00010296

/* Divides the plunder: each man's share is gold10 / crew * 0.8 + 0.5,
   the crew's mood and your fame follow its square root, your own share
   is gold10 * (difficulty + 1) / 20. Then retire, raise the difficulty
   or start a new expedition. Returns CAREER_OVER to end the game, else
   CAREER_IN_TOWN.
   [source: town.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

CareerState DividePlunder(void)

{
  short sVar4;
  ulong uVar1;
  int iVar5;
  char *pcVar2;
  Handle ppcVar3;
  int iVar6;
  double dVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined2 uVar13;
  undefined2 uVar14;
  undefined2 uVar15;
  char word [32];
  Handle part;
  Handle menu;
  PlunderChoice choice;
  short mood;
  short amount;
  double rootShare;
  byte unused6;
  
  unused6 = 1;
  sVar4 = ConfirmAction(CSTR_DIVIDE_PLUNDER);
  if (sVar4 != 0) {
    ClearScreen();
    uVar1 = XbiosRandom();
    PlaySelectedSound(TUNE_GROUP_GOOD_NEWS,(uint)uVar1 & 7);
    uVar14 = 3;
    uVar15 = 0x1c00;
    uVar12 = 3;
    uVar13 = 0x1bf8;
    dVar7 = ducvt(gParty.crew);
    uVar8 = (undefined2)((ulonglong)dVar7 >> 0x30);
    uVar9 = (undefined2)((ulonglong)dVar7 >> 0x20);
    uVar10 = (undefined2)((ulonglong)dVar7 >> 0x10);
    uVar11 = SUB82(dVar7,0);
    dVar7 = ducvt(gParty.gold10);
    dVar7 = drdiv(dVar7,(double)CONCAT62(CONCAT42(CONCAT22(uVar8,uVar9),uVar10),uVar11));
    dVar7 = dlmul(dVar7,(double *)CONCAT22(uVar12,uVar13));
    dVar7 = dladd(dVar7,(double *)CONCAT22(uVar14,uVar15));
    amount = idcvt(dVar7);
    dVar7 = dicvt(amount);
    rootShare = sqrt(dVar7);
    dVar7 = dldiv(rootShare,(double *)&dv_2_3);
    mood = idcvt(dVar7);
    if (3 < mood) {
      mood = 3;
    }
    iVar6 = (int)gFame;
    iVar5 = idcvt(rootShare);
    gFame = (sbyte)((long)(iVar6 + iVar5 + 1) / 2);
    pcVar2 = FormatIndString(word,CSTL_ATTITUDE,mood);
    ShowCStrWindowFormatted
              (16,2,CSTR_AMID_GREAT_ANTICIPATION_PLUNDER,amount,(int)((ulong)pcVar2 >> 0x10),
               (int)pcVar2);
    WaitClickToContinue(96,176);
    uVar8 = 0;
    uVar9 = 0x14;
    uVar1 = vrmul((ulong)gParty.gold10,(ulong)(gDifficulty + 1));
    uVar1 = vrdiv(uVar1,CONCAT22(uVar8,uVar9));
    sVar4 = (short)uVar1;
    iVar5 = (gDifficulty & 3) * 2 + 2;
    amount = sVar4;
    pcVar2 = FormatIndString(word,CSTL_DIFFICULTY,(uint)gDifficulty);
    ShowCStrWindowFormatted
              (16,64,CSTR_CAPTAIN_PARTY_RECEIVE_OFFICERS,(int)((ulong)pcVar2 >> 0x10),(int)pcVar2,
               iVar5,sVar4);
    WaitClickToContinue(96,176);
    gPersonalGold10 = amount + gPersonalGold10;
    CheckCareerOver();
    menu = GetCStr(CSTR_CREW_SWAGGERS_OFF_SQUANDER);
    HandToHand(&menu);
    if (gDifficulty < DIFFICULTY_SWASHBUCKLER) {
      pcVar2 = FormatIndString(word,CSTL_DIFFICULTY,gDifficulty + 1);
      uVar8 = (undefined2)((ulong)pcVar2 >> 0x10);
      uVar9 = SUB42(pcVar2,0);
      ppcVar3 = GetCStr(CSTR_ADVANCE_LEVEL);
      ppcVar3 = FormatHandle(ppcVar3,uVar8,uVar9);
      AppendHandleToString(menu,ppcVar3);
      DisposeHandle(ppcVar3);
    }
    choice = ShowMenuHandle(16,64,menu);
    DisposeHandle(menu);
    if ((choice == PLUNDER_RETIRE) && (sVar4 = ConfirmAction(CSTR_END_GAME), sVar4 != 0)) {
      return CAREER_OVER;
    }
    if (choice == PLUNDER_ADVANCE) {
      gDifficulty = gDifficulty + DIFFICULTY_JOURNEYMAN;
    }
    NewExpedition();
  }
  return CAREER_IN_TOWN;
}


// ===== NewExpedition @ 00010570

/* The ship is careened and refitted: 4 x 26 days pass, a new party.
   [source: town.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void NewExpedition(void)

{
  ShowCStrWindow(8,8,CSTR_SHIP_CAREENED_REFITTED_PROVISIONS);
  WaitClickToContinue(96,176);
  gDiscontent = 0xf0;
  AdvanceDays(0x1a,16,144);
  AdvanceDays(0x1a,16,144);
  AdvanceDays(0x1a,16,144);
  AdvanceDays(0x1a,16,144);
  ResetParty(gParty.gold10);
  return;
}


// ===== VisitMerchant @ 00010602

/* The merchant (Spanish towns refuse when their prosperity exceeds the
   embargo + 25 * your Spanish rank). In port the shipwright buys ships and
   repairs damage first. Prices and amounts follow prosperity, citizens and
   the season, then the town's cheap / dear flags. A trade of more than 200
   gold makes the town more prosperous.
   [source: town.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void VisitMerchant(void)

{
  long lVar1;
  Handle ppcVar2;
  short sVar4;
  int iVar5;
  uint uVar6;
  ulong uVar3;
  int iVar7;
  double dVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  double *right;
  undefined2 uVar12;
  undefined2 uVar13;
  undefined2 uVar14;
  undefined2 uVar15;
  undefined2 uVar16;
  ushort amounts [5];
  ushort prices [8];
  char message [64];
  short damagedShips;
  short choice;
  Handle menu;
  double priceBase;
  ushort goldBefore;
  
  damagedShips = 0;
  lVar1 = (long)gCurrentCityIndex * 2;
  if ((gCityNation == NATION_SPAIN) &&
     ((uint)gMainTables.spanishEmbargo + (uint)gRank[0] * 0x19 < (uint)gCurrentCity->prosperity)) {
    ShowCStrWindow(40,160,CSTR_WE_DO_NOT_TRADE);
    WaitClickToContinue(96,176);
  }
  else {
    ClearScreen();
    DrawPictureEx(88,80,ANIM_MERCH,(uint)gMerchantPictureVariants[lVar1],
                  (uint)gMerchantPictureVariants[lVar1 + 1]);
    GetLastPictureVariants(gMerchantPictureVariants + lVar1,gMerchantPictureVariants + lVar1 + 1);
    if ((1 < gParty.shipCount) && (gPartyLocation != LOC_IN_TOWN_ON_FOOT)) {
      FormatIndString(message,CSTL_SHIPWRIGHT,SHIPWRIGHT_SOLD);
      do {
        ppcVar2 = ShipPriceList(SHIPWRIGHT_SELL,prices);
        sVar4 = ShowMenuHandle(8,16,ppcVar2);
        DisposeHandle(ppcVar2);
        if (sVar4 == 0) break;
        RemoveShip(sVar4 + -1,1,0);
        gParty.gold10 = prices[sVar4 + -1] + gParty.gold10;
        ShowTextWindow(0,160,message);
      } while (1 < gParty.shipCount);
    }
    for (uVar6 = 0; uVar6 < gParty.shipCount; uVar6 = uVar6 + 1) {
      if (gParty.ships[(int)uVar6].damage != 0) {
        damagedShips = damagedShips + 1;
      }
    }
    if ((damagedShips != 0) && (gPartyLocation != LOC_IN_TOWN_ON_FOOT)) {
      FormatIndString(message,CSTL_SHIPWRIGHT,SHIPWRIGHT_REPAIRED);
      do {
        ppcVar2 = ShipPriceList(SHIPWRIGHT_REPAIR,prices);
        sVar4 = ShowMenuHandle(32,16,ppcVar2);
        DisposeHandle(ppcVar2);
        if (sVar4 == 0) break;
        gParty.ships[(long)sVar4 + -1].damage = 0;
        gParty.gold10 = gParty.gold10 - prices[sVar4 + -1];
        ShowTextWindow(0,160,message);
        damagedShips = damagedShips + -1;
      } while (damagedShips != 0);
    }
    uVar11 = 3;
    uVar12 = 0x1c10;
    uVar9 = 3;
    uVar10 = 0x1c10;
    if (gMonth < 7) {
      iVar5 = 6 - gMonth;
    }
    else {
      iVar5 = -(6 - gMonth);
    }
    dVar8 = dicvt(iVar5);
    dVar8 = dladd(dVar8,(double *)CONCAT22(uVar9,uVar10));
    uVar9 = (undefined2)((ulonglong)dVar8 >> 0x30);
    uVar10 = (undefined2)((ulonglong)dVar8 >> 0x20);
    uVar13 = (undefined2)((ulonglong)dVar8 >> 0x10);
    uVar14 = SUB82(dVar8,0);
    dVar8 = ducvt((uint)gCurrentCity->prosperity);
    dVar8 = drmul(dVar8,(double)CONCAT62(CONCAT42(CONCAT22(uVar9,uVar10),uVar13),uVar14));
    priceBase = dldiv(dVar8,(double *)CONCAT22(uVar11,uVar12));
    for (iVar5 = 0; goldBefore = gParty.gold10, iVar5 < 4; iVar5 = iVar5 + 1) {
      dVar8 = dicvt(0x96);
      uVar9 = (undefined2)((ulonglong)dVar8 >> 0x30);
      uVar10 = (undefined2)((ulonglong)dVar8 >> 0x20);
      uVar11 = (undefined2)((ulonglong)dVar8 >> 0x10);
      uVar12 = SUB82(dVar8,0);
      right = &priceBase;
      dVar8 = ducvt(gCurrentCity->citizens100 + 10);
      dVar8 = dlmul(dVar8,right);
      dVar8 = drdiv(dVar8,(double)CONCAT62(CONCAT42(CONCAT22(uVar9,uVar10),uVar11),uVar12));
      uVar6 = udcvt(dVar8);
      amounts[iVar5] = uVar6;
      if (amounts[iVar5] == 0) {
        iVar7 = 0;
      }
      else {
        uVar3 = XbiosRandom();
        iVar7 = (int)((uVar3 & 0xffff) % (ulong)amounts[iVar5]);
      }
      amounts[iVar5] = iVar7 + amounts[iVar5];
      dVar8 = dicvt(iVar5 / 2);
      uVar13 = (undefined2)((ulonglong)dVar8 >> 0x30);
      uVar14 = (undefined2)((ulonglong)dVar8 >> 0x20);
      uVar15 = (undefined2)((ulonglong)dVar8 >> 0x10);
      uVar16 = SUB82(dVar8,0);
      dVar8 = dicvt(3);
      uVar9 = (undefined2)((ulonglong)dVar8 >> 0x30);
      uVar10 = (undefined2)((ulonglong)dVar8 >> 0x20);
      uVar11 = (undefined2)((ulonglong)dVar8 >> 0x10);
      uVar12 = SUB82(dVar8,0);
      dVar8 = dicvt(0x32);
      dVar8 = drdiv(priceBase,dVar8);
      dVar8 = dradd(dVar8,(double)CONCAT62(CONCAT42(CONCAT22(uVar9,uVar10),uVar11),uVar12));
      dVar8 = drsub(dVar8,(double)CONCAT62(CONCAT42(CONCAT22(uVar13,uVar14),uVar15),uVar16));
      uVar6 = udcvt(dVar8);
      prices[iVar5] = uVar6;
      if (((uint)gCurrentCity->flags & 1 << (3U - iVar5 & 0x3f)) != 0) {
        prices[iVar5] = (prices[iVar5] >> 1) + 1;
      }
      if ((1 < iVar5) && (((uint)gCurrentCity->flags & 1 << (6U - iVar5 & 0x3f)) != 0)) {
        prices[iVar5] = prices[iVar5] << 1;
      }
    }
    amounts[0] = amounts[0] * 0xf;
    if (0x9c4 < amounts[0]) {
      amounts[0] = 0x9c4;
    }
    prices[0] = 1;
    prices[4] = 5;
    amounts[4] = 0;
    if (gMerchantGold != 0xffff) {
      amounts[0] = gMerchantGold;
    }
    TradeScreen(TRADE_MERCHANT,amounts,(short *)prices);
    gMerchantGold = amounts[0];
    if (goldBefore < gParty.gold10) {
      uVar6 = -(goldBefore - gParty.gold10);
    }
    else {
      uVar6 = goldBefore - gParty.gold10;
    }
    if (0x14 < uVar6) {
      uVar6 = (int)(((ulong)gCurrentCity->prosperity * 0x13) / 0x14) + 0xc;
      if (0xff < uVar6) {
        uVar6 = 0xff;
      }
      gCurrentCity->prosperity = (byte)uVar6;
    }
  }
  return;
}


// ===== ShipPriceList @ 00010b3c

/* The shipwright's menu: mode SHIPWRIGHT_SELL sells ships ((10 - damage) *
   (type + 1) * 5 each), SHIPWRIGHT_REPAIR repairs them (damage * (type + 1) * 5). The prices go to
   prices[]; returns the menu text.
   [source: town.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

Handle ShipPriceList(ShipwrightLine mode,ushort *prices)

{
  int iVar3;
  char *pcVar1;
  ushort price;
  char *pcVar2;
  short index;
  Handle src;
  uint i;
  Ship *ship;
  undefined2 uVar4;
  undefined2 uVar5;
  ushort uVar6;
  byte type;
  short factor;
  Handle list;
  char fmt [32];
  char word [32];
  char damagedWord [32];
  
  FormatIndString(word,CSTL_SHIPWRIGHT,mode);
  iVar3 = strlen(word);
  PtrToHand(word,&list,(long)iVar3 + 1);
  pcVar1 = FormatIndString(word,CSTL_SHIPWRIGHT,SHIPWRIGHT_NO_THANKS);
  AppendCStringToHandle(list,pcVar1);
  ship = gParty.ships;
  for (i = 0; i < gParty.shipCount; i = i + 1) {
    type = ship->type;
    factor = (int)((int)(char)*ship & 0xf0U) >> 4;
    if (mode == SHIPWRIGHT_SELL) {
      factor = 10 - factor;
    }
    price = factor * (type + 1) * 5;
    prices[(int)i] = price;
    if (ship->damage == 0) {
      damagedWord[0] = '\0';
    }
    else {
      FormatIndString(damagedWord,CSTL_SHIP_TYPES,SHIP_NAME_DAMAGED);
    }
    if ((type == 5) && (gEra < ERA_1640)) {
      type = 8;
    }
    pcVar1 = damagedWord;
    uVar6 = price;
    pcVar2 = FormatIndString(word,CSTL_SHIP_TYPES,(uint)type);
    uVar4 = (undefined2)((ulong)pcVar2 >> 0x10);
    uVar5 = SUB42(pcVar2,0);
    if (price == 0) {
      index = SHIPWRIGHT_NO_DAMAGE;
    }
    else {
      index = SHIPWRIGHT_PRICE;
    }
    pcVar2 = FormatIndString(fmt,CSTL_SHIPWRIGHT,index);
    src = FormatCString(pcVar2,uVar4,uVar5,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1,uVar6);
    AppendHandleToString(list,src);
    DisposeHandle(src);
    ship = ship + 1;
  }
  return list;
}


// ===== TownMenu @ 00010cd0

/* The town menu: governor, tavern, merchant, divide the plunder, travel,
   leave. Three days pass for each choice except travelling. Returns
   CAREER_AT_SEA when leaving, CAREER_OVER to end the game.
   [source: town.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

CareerState TownMenu(void)

{
  TownChoice choice;
  CareerState CVar1;
  byte again;
  short days;
  
  again = 1;
  if ((gGameFlags & GF_LOADED_GAME) == GF_NONE) {
    days = 3;
  }
  else {
    days = 0;
    gGameFlags = gGameFlags & ~GF_LOADED_GAME;
  }
  while (again == 1) {
    if (days != 0) {
      AdvanceDays(days,16,144);
    }
    days = 3;
    if (gCurrentCity->citizens100 < 6) {
      gVisitFlags = gVisitFlags | VF_GOVERNOR_DONE;
    }
    gDisabledChoices = gVisitFlags & (VF_NO_DIVIDE|VF_GOVERNOR_DONE);
    choice = ShowCStrMenuFormatted(112,120,CSTR_BUSTLING_ACTIVITY_WHAT_WILL,gCurrentCity->name);
    switch(choice) {
    case TOWN_GOVERNOR:
      VisitGovernor();
      break;
    case TOWN_TAVERN:
      VisitTavern();
      break;
    case TOWN_MERCHANT:
      VisitMerchant();
      break;
    case TOWN_DIVIDE:
      CVar1 = DividePlunder();
      again = (byte)CVar1;
      break;
    case TOWN_INFORMATION:
      TravelMenu();
      days = 0;
      break;
    case TOWN_LEAVE:
      again = 0;
    }
  }
  return (CareerState)again;
}


// ===== CheckEvilSpaniardInTown @ 00010dd0

/* An evil Spaniard in this town: he flees to a random town and fights a
   duel; beaten, he tells where a relative is and leaves a piece of a
   treasure map. Returns 1 when one was here.
   BUG: villainPresent is not updated for the old town nor the flee town.
   [source: town.c]
   ---- analysis note:
   Each active villain in this town (town & 0x3F == gCurrentCityIndex): CStr 0x100 'You spot the
   evil Spaniard',
   he moves to Random() % gTownCount (any town; trail not shifted), Duel(100, id, -1, 0). Won:
   villain removed,
   Anim 28 + CStr 0x101 (where the relative is, CSt#13 [gLostRelative]), AddTreasureMapPiece(1).
   Returns 1 if a villain was here. Names via gNameListSel - 1 while it runs.
   BUG: villainPresent (City +0xA) is not updated: the old town is not cleared, the flee town is not
   set. If the villain had moved in through MoveVillains, this town keeps +128 defenders and is no
   MoveVillains target until a villain that got here another way (created here, or fled here) leaves
   it through MoveVillains, or a new career. The fled villain's next move clears his unflagged flee
   town, which can remove a second villain's flag there. */

short CheckEvilSpaniardInTown(void)

{
  ulong uVar1;
  byte fleeTown;
  FightResult won;
  char *pcVar2;
  Villain *villain;
  char relativeName [32];
  short found;
  int i;
  
  found = 0;
  gNameListSel = gNameListSel + 3 & 3;
  villain = gVillains;
  for (i = 0; i < 4; i = i + 1) {
    if ((villain->nationPlus1 != 0) && ((villain->town & 0x3f) == gCurrentCityIndex)) {
      ShowCStrWindowFormatted(32,64,CSTR_SPOT_EVIL_SPANIARD_SNEAKING,(uint)villain->id);
      WaitClickToContinue(96,176);
      if (gTownCount == 0) {
        fleeTown = 0;
      }
      else {
        uVar1 = XbiosRandom();
        fleeTown = (byte)((uVar1 & 0xffff) % (ulong)gTownCount);
      }
      villain->town = fleeTown;
      StopCurrentSound();
      won = Duel(ANIM_ALLEY,(uint)villain->id,NATION_NONE,0);
      if (won == FIGHT_WON) {
        villain->nationPlus1 = 0;
        PreloadResource(RT_ANIM,ANIM_SPANIARD);
        PreloadResource(RT_CSTR,CSTR_SKILLED_ABLE_SWORDSMAN_I);
        uVar1 = XbiosRandom();
        SelectSound(TUNE_GROUP_GOOD_NEWS,(uint)uVar1 & 7);
        DrawPicture(136,88,ANIM_SPANIARD);
        pcVar2 = FormatIndString(relativeName,CSTL_RELATIVES,(uint)gLostRelative);
        ShowCStrWindowFormatted
                  (8,8,CSTR_SKILLED_ABLE_SWORDSMAN_I,(int)((ulong)pcVar2 >> 0x10),(int)pcVar2);
        PlaySelectedSound(TUNE_GROUP_KEEP,-1);
        WaitClickToContinue(96,176);
        AddTreasureMapPiece(SITE_RELATIVE);
        StopCurrentSound();
      }
      found = 1;
    }
    villain = villain + 1;
  }
  gNameListSel = gNameListSel + 1 & 3;
  return found;
}


// ===== PayGold @ 00010f78

/* Pays gold10 and returns 1; without enough gold says so and returns 0.
   [source: town.c]
   ---- analysis note:
   Pays gold10 from gParty.gold10 and returns 1; not enough: CStr 0x56, WaitClickToContinue, returns
   0.
   Game rules, see analysis/game_rules.md */

short PayGold(ushort gold10)

{
  bool bVar1;
  
  bVar1 = gold10 <= gParty.gold10;
  if (bVar1) {
    gParty.gold10 = gParty.gold10 - gold10;
  }
  else {
    ShowCStrWindow(16,80,CSTR_NOT_ENOUGH_GOLD);
    WaitClickToContinue(96,176);
  }
  return (short)bVar1;
}


// ===== AttackTown @ 00010fc0

/* Attacking the town. The treasure fleet and the silver train each add 100
   soldiers. From the sea a fort is fought as a ship first; on land a
   strong fortified garrison is fought in a land battle first. Then the
   melee; won, the town is sacked.
   [source: town.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short AttackTown(void)

{
  short sVar2;
  short extraout_D0w;
  ulong uVar1;
  FightResult FVar3;
  short extraout_D0w_00;
  short crewElsewhere;
  ushort soldiers10;
  EngineBlockU battle;
  short unused12;
  CStrId message;
  AnimId picture;
  MeleeRecord rec;
  
  picture = ANIM_FORT;
  message = CSTR_MEN_SCALE_WALLS_FORT;
  unused12 = 0;
  soldiers10 = (ushort)gCurrentCity->soldiers10;
  crewElsewhere = 0;
  if (gSilverTrainTown == gCurrentCityIndex) {
    soldiers10 = soldiers10 + 10;
  }
  if (gTreasureFleetTown == gCurrentCityIndex) {
    soldiers10 = soldiers10 + 10;
  }
  if (0xfe < soldiers10) {
    soldiers10 = 0xff;
  }
  gCurrentCity->soldiers10 = (byte)soldiers10;
  if (gPartyLocation == LOC_IN_PORT) {
    if (gCurrentCity->forts != 0) {
      gEncounterShip = &gMainTables.fortShip;
      gMainTables.fortShip.type = 8;
      gMainTables.fortShip.nation = (Nation8)gCityNation;
      gMainTables.fortShip.crew = (byte)(gCurrentCity->soldiers10 + 1 >> 1);
      gMainTables.fortShip.guns = (gCurrentCity->forts & 7) * '\f';
      gMainTables.fortShip.quality = 0;
      sVar2 = StartSeaBattle(&battle.sea,1,0);
      if (sVar2 == 0) {
        return 0;
      }
      gCurrentCity->soldiers10 =
           (char)((long)battle.sea.enemyCrew / 10) + (char)(gCurrentCity->soldiers10 + 1 >> 1);
      crewElsewhere = battle.sea.crewElsewhere;
    }
  }
  else if (((gParty.crew <= (uint)gCurrentCity->soldiers10 * 0xf) && (gCurrentCity->forts != 0)) &&
          (9 < gCurrentCity->soldiers10)) {
    SetupCoastalBattle(&battle.land,COAST_TOWN_ATTACK);
    sVar2 = LandBattle(&battle.land);
    if (sVar2 == 0) {
      AddLogEntry(LOG_ATTACK_REPULSED,gCurrentCityIndex);
      if (gParty.crew < 2) {
        CapturedByEnemy();
        return extraout_D0w;
      }
      sVar2 = CheckCrewAndHold();
      return sVar2;
    }
  }
  if (gCurrentCity->forts == 0) {
    picture = ANIM_ALLEY;
    message = CSTR_MEN_ENTER_TOWN_ENCOUNTER;
  }
  ShowCStrWindow(24,24,message);
  WaitClickToContinue(96,176);
  uVar1 = XbiosRandom();
  rec.moraleP = (int)((uVar1 & 0xffff) % 3) + (int)gParty.morale / 2 + 3;
  rec.moraleE = gCurrentCity->forts + 5;
  rec.menE = (uint)gCurrentCity->soldiers10 * 10 + 5;
  rec.menP = gParty.crew - crewElsewhere;
  rec.nation = (undefined1)gCityNation;
  rec.skill = 0;
  rec.mode = MELEE_CREW;
  rec.opponent = 4;
  FVar3 = Melee(picture,&rec);
  if (FVar3 == FIGHT_FLED) {
    gFame = gFame + -1;
    ApplyRepChange(-1);
    sVar2 = extraout_D0w_00;
  }
  else {
    gCurrentCity->soldiers10 = (byte)((long)(rec.menE + 9) / 10);
    SackTown();
    sVar2 = InquireAboutVillains(0,gCurrentCityIndex);
  }
  return sVar2;
}


// ===== ArriveAtTown @ 00011294

/* Arriving at a town: the welcome text (forts, treasure fleet, silver
   train), then sail in (a hostile fort may open fire and sink a ship),
   attack, sneak in, or leave. Returns CAREER_AT_SEA to leave, CAREER_IN_TOWN to
   enter the town.
   [source: town.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

CareerState ArriveAtTown(void)

{
  char *pcVar1;
  char *pcVar2;
  Handle text;
  AnimId id;
  ArriveChoice menuChoice;
  int iVar4;
  ulong uVar3;
  ulong uVar5;
  bool coastal;
  double dVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  short index;
  undefined2 uVar11;
  short sVar12;
  undefined2 uVar13;
  short inPort;
  double welcome;
  char word [8];
  char fortLine [8];
  char nationAdj [48];
  ArriveChoice choice;
  byte result;
  char overland;
  Handle fleetText;
  Handle fortText;
  Handle message;
  
  fleetText = (Handle)0x0;
  coastal = (gCurrentCity->flags & CITY_OVERLAND) == CITY_NONE;
  result = 0xff;
  ClearScreen();
  if (gCurrentCity->forts < 2) {
    if (gCurrentCity->forts == 1) {
      if (coastal) {
        sVar12 = ARRIVAL_ONE_FORT;
      }
      else {
        sVar12 = ARRIVAL_ONE_FORT_LAND;
      }
      pcVar1 = FormatIndString(word,CSTL_TOWN_ARRIVAL_LINES,sVar12);
      fortText = FormatCString(pcVar1);
    }
    else {
      fortText = (Handle)0x0;
    }
  }
  else {
    pcVar1 = FormatIndString(word,CSTL_NUMBER_WORDS,(uint)gCurrentCity->forts);
    uVar7 = (undefined2)((ulong)pcVar1 >> 0x10);
    uVar8 = SUB42(pcVar1,0);
    if (coastal) {
      sVar12 = ARRIVAL_FORTS;
    }
    else {
      sVar12 = ARRIVAL_FORTS_LAND;
    }
    pcVar1 = FormatIndString(fortLine,CSTL_TOWN_ARRIVAL_LINES,sVar12);
    fortText = FormatCString(pcVar1,uVar7,uVar8);
  }
  if (gCurrentCityIndex == gTreasureFleetTown) {
    fleetText = NewHandle(0);
    pcVar1 = FormatIndString(word,CSTL_TOWN_ARRIVAL_LINES,ARRIVAL_FLEET);
    AppendCStringToHandle(fleetText,pcVar1);
  }
  if (gCurrentCityIndex == gSilverTrainTown) {
    if (fleetText == (Handle)0x0) {
      fleetText = NewHandle(0);
    }
    pcVar1 = FormatIndString(word,CSTL_TOWN_ARRIVAL_LINES,ARRIVAL_TRAIN);
    AppendCStringToHandle(fleetText,pcVar1);
  }
  uVar11 = (undefined2)((ulong)fleetText >> 0x10);
  uVar13 = SUB42(fleetText,0);
  pcVar1 = FormatIndString(nationAdj,CSTL_NATION_ADJ,gCityNation);
  uVar9 = (undefined2)((ulong)pcVar1 >> 0x10);
  uVar10 = SUB42(pcVar1,0);
  uVar7 = (undefined2)((ulong)fortText >> 0x10);
  uVar8 = SUB42(fortText,0);
  pcVar1 = gCurrentCity->name;
  if (coastal) {
    sVar12 = ARRIVAL_SEASIDE;
  }
  else {
    sVar12 = ARRIVAL_INLAND;
  }
  pcVar2 = FormatIndString(word,CSTL_TOWN_ARRIVAL_LINES,sVar12);
  text = GetCStr(CSTR_ARRIVED_LOVELY);
  text = FormatHandle(text,pcVar2,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1,uVar7,uVar8,uVar9,uVar10,
                      uVar11,uVar13);
  if (fortText != (Handle)0x0) {
    DisposeHandle(fortText);
  }
  if (fleetText != (Handle)0x0) {
    DisposeHandle(fleetText);
  }
  if (coastal) {
    id = ANIM_TOWN2;
  }
  else {
    id = ANIM_TOWN2_B;
  }
  DrawPicture(164,64,id);
  Setcolor(COLOR_FLAG,gNationFlagColors[(int)(uint)gCurrentCity->nation]);
  if ((gPartyLocation & LOC_ON_FOOT) == LOC_AT_SEA) {
    sVar12 = ARRIVAL_SAIL_IN;
  }
  else {
    sVar12 = ARRIVAL_MARCH_IN;
  }
  FormatIndString(word,CSTL_TOWN_ARRIVAL_LINES,sVar12);
switchD_00011558_default:
  if (result != 0xff) {
    DisposeHandle(text);
    return (CareerState)result;
  }
  ShowTextWindowHandle(2,2,text);
  menuChoice = ShowCStrMenuFormatted(2,72,CSTR_WHAT_WILL_DO,(int)((ulong)word >> 0x10),(int)word);
  gVisitFlags = gVisitFlags & (VF_TAVERN_DONE|VF_GOVERNOR_DONE);
  if (gLastVisitedCity != gCurrentCityIndex) {
    gMerchantGold = 0xffff;
    gVisitFlags = VF_NONE;
  }
  gLastVisitedCity = gCurrentCityIndex;
  switch(menuChoice) {
  case ARRIVE_ENTER:
    uVar7 = 3;
    uVar8 = 0x1c18;
    dVar6 = ducvt(gParty.crew);
    dVar6 = dldiv(dVar6,(double *)CONCAT22(uVar7,uVar8));
    uVar7 = (undefined2)((ulonglong)dVar6 >> 0x30);
    uVar8 = (undefined2)((ulonglong)dVar6 >> 0x20);
    uVar9 = (undefined2)((ulonglong)dVar6 >> 0x10);
    uVar10 = SUB82(dVar6,0);
    dVar6 = dicvt((int)gCurrentCity->attitude + (int)gReputation[(int)gCityNation]);
    welcome = drsub(dVar6,(double)CONCAT62(CONCAT42(CONCAT22(uVar7,uVar8),uVar9),uVar10));
    uVar7 = 3;
    uVar8 = 0x1c20;
    uVar3 = XbiosRandom();
    dVar6 = ducvt((uint)uVar3);
    dVar6 = dldiv(dVar6,(double *)CONCAT22(uVar7,uVar8));
    ddrmul(&welcome,dVar6);
    iVar4 = ilcmp(welcome,(double *)&dv_m0_5);
    if ((0 < iVar4) || (gCurrentCity->forts == 0)) {
LAB_00011620:
      result = 1;
      goto switchD_00011558_default;
    }
    ClearScreen();
    ShowCStrWindow(8,16,CSTR_APPROACH_TOWN_FORT_OPENS);
    iVar4 = ilcmp(welcome,(double *)&dv_m1);
    if ((0 < iVar4) || (gPartyLocation != LOC_IN_PORT)) {
      WaitClickToContinue(96,176);
      goto switchD_00011558_default;
    }
    ShowCStrWindow(8,48,CSTR_ONE_SHIPS_SUNK);
    WaitClickToContinue(96,176);
    inPort = 1;
    sVar12 = 0;
    if (gParty.shipCount == 0) {
      index = 0;
    }
    else {
      uVar5 = (ulong)gParty.shipCount;
      uVar3 = XbiosRandom();
      index = (short)((uVar3 & 0xffff) % uVar5);
    }
    RemoveShip(index,sVar12,inPort);
    break;
  case ARRIVE_ATTACK:
    AttackTown();
    break;
  case ARRIVE_SNEAK:
    gVisitFlags = gVisitFlags | (VF_NO_DIVIDE|VF_TAVERN_DONE);
    uVar3 = XbiosRandom();
    if (-(int)((uVar3 & 0xffff) % 0x32) < (int)gFame * (int)gCurrentCity->attitude)
    goto LAB_00011620;
    ShowCStrWindow(16,16,CSTR_SNEAK_INTO_TOWN_RECOGNIZED);
    Duel(ANIM_ALLEY,OPP_GUARD,(uint)gCurrentCity->nation,1);
    break;
  case ARRIVE_LEAVE:
    ClearScreen();
    break;
  default:
    goto switchD_00011558_default;
  }
  result = 0;
  goto switchD_00011558_default;
}


// ===== CityInformationScreen @ 00011782

/* The screen: lists all towns (unknown ones in the plain text colour) and
   shows ShowCityInfo for each one clicked, until the Continue button.
   [source: cityinfo.c]
   ---- analysis note:
   Named: CSt# 0x84 "City Information / Select a city:" list of known towns coloured by nation;
   shows ShowCityInfo for the clicked one */

void CityInformationScreen(void)

{
  short sel;
  int i;
  City *city;
  BitMap *savePtr;
  BitMap saveBits;
  short done;
  char title [64];
  Rect buttonRect;
  Rect listRect;
  Rect frame;
  bool doneFlag;
  
  doneFlag = false;
  FillScreenColor(gScreenBits.baseAddr,0);
  frame.right = (gThePort->portRect).right;
  frame.bottom = (gThePort->portRect).bottom;
  frame.left = (gThePort->portRect).left;
  frame.top = (gThePort->portRect).top;
  InsetRect(&frame,0,2);
  frame.top = frame.top + 18;
  FillRectColor(&frame,gThePort->bkColor);
  DrawWindowFrame(&frame,9);
  InsetRect(&frame,5,5);
  SetOrigin(-frame.left,-frame.top);
  MoveTo(2,18);
  FormatIndString(title,CSTL_CITY_INFO_TITLES,TITLE_CITY_INFORMATION);
  DrawCString(title);
  MoveTo(2,36);
  FormatIndString(title,CSTL_CITY_INFO_TITLES,TITLE_SELECT_CITY);
  DrawCString(title);
  buttonRect.left = 206;
  buttonRect.right = 282;
  buttonRect.top = 14;
  buttonRect.bottom = 30;
  ShowSingleButton(&buttonRect,CSTR_CONTINUE);
  city = gCityData.cities;
  for (i = 0; i < gTownCount; i = i + 1) {
    MoveTo(gCityListColumnX[i % 3],(i / 3) * 9 + 53);
    if ((city->flags & CITY_KNOWN) == CITY_NONE) {
      gThePort->fgColor = COLOR_TEXT;
    }
    else {
      gThePort->fgColor = gCityListNationColors[(int)(uint)city->nation];
    }
    DrawCString(city->name);
    city = city + 1;
  }
  SetOrigin(0,0);
  gThePort->fgColor = COLOR_BLACK;
  listRect.left = 2;
  listRect.top = 46;
  listRect.right = 308;
  listRect.bottom = (gTownCount / 3) * 9 + 45;
  saveBits.bounds.top = 0;
  saveBits.bounds.left = 0;
  saveBits.bounds.right = frame.right + -152;
  saveBits.bounds.bottom = 80;
  saveBits.rowBytes = (int)(frame.right - 0x89U & 0xfff0) >> 1;
  saveBits.baseAddr = (*gSpriteOffscreen)->baseAddr;
  savePtr = &saveBits;
  while (!doneFlag) {
    SetOrigin(-frame.left,-frame.top);
    sel = SelectCityFromList(&listRect,gTownCount);
    SetOrigin(0,0);
    if (sel < 0) {
      doneFlag = true;
    }
    else {
      SaveScreenBits(&savePtr,152,2);
      ShowCityInfo(gCityData.cities + sel,152,2);
      do {
        GetNextEventHotkeys(-1,&gEvent);
      } while (gEvent.what != MOUSE_UP);
      RestoreScreenBits(&savePtr,152,2);
    }
  }
  MaybeDisposeSingleButton();
  return;
}


// ===== ShowCityInfo @ 00011a72

/* The town's details at (x, y) in a blue frame. Unknown town:
   CSt#131[1] "(no info)". Known: CSt#131[0], formatted with the nation
   colour (the %c code 16 + nation), the name, the nation, the forts line, soldiers, citizens, the
   gold line and the prosperity word.
   [source: cityinfo.c]
   ---- analysis note:
   City text at (x, y), frame style 1. Unknown town: CSt#0x83[1] '(no info)'. Known:
   CSt#0x83[0] '%c %s (%s) %h %d soldiers %d citizens %h %s' = nation colour, name, CSt#9[nation],
   forts line,
   soldiers10 * 10, citizens100 * 100, gold line, CSt#14[prosperity >> 6]; FormatCString formats
   them. */

void ShowCityInfo(City *city,short x,short y)

{
  char *s;
  char *pcVar1;
  uint gold1000;
  int citizens;
  int soldiers;
  char *format;
  undefined2 uVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  char tmpBuf [8];
  char pluralBuf [8];
  char prosperityBuf [16];
  char buf [96];
  Handle goldLine;
  Handle fortsLine;
  Handle text;
  int colour;
  
  fortsLine = (Handle)0x0;
  goldLine = (Handle)0x0;
  if ((city->flags & CITY_KNOWN) == CITY_NONE) {
    pcVar1 = city->name;
    s = FormatIndString(tmpBuf,CSTL_CITY_INFO_LINES,INFO_UNKNOWN);
    text = FormatCString(s,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1);
  }
  else {
    if (city->forts != 0) {
      if (city->forts == 1) {
        uVar2 = 0;
        uVar3 = 0;
      }
      else {
        pcVar1 = FormatIndString(pluralBuf,CSTL_NUMBER_WORDS,NUMBER_WORDS_PLURAL);
        uVar2 = (undefined2)((ulong)pcVar1 >> 0x10);
        uVar3 = SUB42(pcVar1,0);
      }
      pcVar1 = FormatIndString(tmpBuf,CSTL_NUMBER_WORDS,(uint)city->forts);
      uVar4 = (undefined2)((ulong)pcVar1 >> 0x10);
      uVar5 = SUB42(pcVar1,0);
      pcVar1 = FormatIndString(prosperityBuf,CSTL_CITY_INFO_LINES,INFO_FORTS);
      fortsLine = FormatCString(pcVar1,uVar4,uVar5,uVar2,uVar3);
    }
    if (city->gold1000 != 0) {
      gold1000 = (uint)city->gold1000;
      pcVar1 = FormatIndString(tmpBuf,CSTL_CITY_INFO_LINES,INFO_GOLD);
      goldLine = FormatCString(pcVar1,gold1000);
    }
    pcVar1 = FormatIndString(prosperityBuf,CSTL_PROSPERITY,(uint)(city->prosperity >> 6));
    uVar6 = (undefined2)((ulong)pcVar1 >> 0x10);
    uVar7 = SUB42(pcVar1,0);
    uVar4 = (undefined2)((ulong)goldLine >> 0x10);
    uVar5 = SUB42(goldLine,0);
    citizens = (uint)city->citizens100 * 100;
    soldiers = (uint)city->soldiers10 * 10;
    uVar2 = (undefined2)((ulong)fortsLine >> 0x10);
    uVar3 = SUB42(fortsLine,0);
    s = FormatIndString(tmpBuf,CSTL_NATION_ADJ,(uint)city->nation);
    pcVar1 = city->name;
    colour = city->nation + 0x10;
    format = FormatIndString(buf,CSTL_CITY_INFO_LINES,INFO_KNOWN);
    text = FormatCString(format,colour,pcVar1,s,uVar2,uVar3,soldiers,citizens,uVar4,uVar5,uVar6,
                         uVar7);
    if (fortsLine != (Handle)0x0) {
      DisposeHandle(fortsLine);
    }
    if (goldLine != (Handle)0x0) {
      DisposeHandle(goldLine);
    }
  }
  HLock(text);
  gNextFrameStyle = 1;
  ShowTextWindow(x,y,*text);
  DisposeHandle(text);
  return;
}


// ===== SelectCityFromList @ 00011c30

/* Tracks the mouse over the city list (count entries), highlighting the
   entry under it. Returns the index of the entry released on, or
   SELECT_CONTINUE when the Continue button was clicked.
   [source: cityinfo.c]
   ---- analysis note:
   Named: mouse tracking over the 3-column city list, returns the city index or -1 (Continue button)
    */

short SelectCityFromList(Rect *listRect,short count)

{
  short sVar1;
  int hovered;
  EventRecord event;
  Rect itemRect;
  Point pt;
  short result;
  short previous;
  short item;
  
  result = -2;
  previous = count + 1;
  do {
    do {
      do {
        do {
          while( true ) {
            if (result != -2) {
              return result;
            }
            GetNextEventHotkeys(-1,&event);
            pt = event.where;
            LocalToGlobal(&pt);
            sVar1 = PtInRect(pt,listRect);
            if (sVar1 == 0) {
              hovered = count + 1;
            }
            else {
              sVar1 = CityListColumnFromX(pt.h);
              hovered = sVar1 + ((pt.v + -0x2f) / 9) * 3;
            }
            if (hovered != previous) {
              if (previous <= count) {
                GetCityListItemRect(&itemRect,previous);
                HideCursor();
                InvertRect(&itemRect);
                ShowCursor();
              }
              if (hovered <= count) {
                GetCityListItemRect(&itemRect,hovered);
                HideCursor();
                InvertRect(&itemRect);
                ShowCursor();
              }
            }
            previous = hovered;
            if (event.what != MOUSE_UP) break;
            if (hovered <= count) {
              InvertRect(&itemRect);
              result = hovered;
            }
          }
        } while (event.what != MOUSE_DOWN);
        sVar1 = PtInSingleButton(pt);
      } while (sVar1 == 0);
      sVar1 = TrackSingleButton(pt);
    } while (sVar1 == 0);
    result = -1;
  } while( true );
}


// ===== GetCityListItemRect @ 00011d8c

/* The rectangle of list entry index (three per row).
   [source: cityinfo.c]
   ---- analysis note:
   Named: rectangle of entry n in the 3-column city list (column x table 0x3741e) */

void GetCityListItemRect(Rect *r,short index)

{
  r->left = gCityListColumnX[index % 3];
  r->top = (index / 3) * 9 + 47;
  r->right = gCityListColumnX[index % 3 + 1] + -1;
  r->bottom = r->top + 7;
  return;
}


// ===== CityListColumnFromX @ 00011df8

/* The list column (0-2) of an x coordinate.
   [source: cityinfo.c]
   ---- analysis note:
   Named: column index for an x coordinate (table 0x37420) */

short CityListColumnFromX(short x)

{
  int iVar1;
  short *psVar2;
  
  psVar2 = gCityListColumnX;
  iVar1 = 0;
  while (psVar2 = psVar2 + 1, *psVar2 < x) {
    iVar1 = iVar1 + 1;
  }
  return iVar1;
}


// ===== TownGrowth @ 00011e1e

/* Each month a quarter of the towns grow: prosperity, citizens, the
   treasury and the garrison drift towards values set by each other.
   [source: monthly.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void TownGrowth(void)

{
  byte bVar1;
  ulong uVar2;
  int iVar3;
  uint uVar4;
  int i;
  long lVar5;
  
  lVar5 = 0x39bd4;
  for (i = 0; i < gTownCount; i = i + 1) {
    uVar2 = XbiosRandom();
    if ((uVar2 & 3) == 0) {
      if (*(char *)(lVar5 + 8) == -1) {
        uVar4 = 0;
      }
      else {
        bVar1 = *(byte *)(lVar5 + 8);
        uVar2 = XbiosRandom();
        uVar4 = (uint)((uVar2 & 0xffff) % (ulong)(0xff - bVar1));
      }
      *(char *)(lVar5 + 8) = (char)(uVar4 >> 5) + *(char *)(lVar5 + 8);
      if (*(char *)(lVar5 + 8) == '\0') {
        iVar3 = 0;
      }
      else {
        bVar1 = *(byte *)(lVar5 + 8);
        uVar2 = XbiosRandom();
        iVar3 = (int)((uVar2 & 0xffff) % (ulong)bVar1);
      }
      *(char *)(lVar5 + 6) = (char)((uint)(iVar3 + gMonth * 0x18) >> 8) + *(char *)(lVar5 + 6);
      uVar4 = iVar3 * (uint)*(byte *)(lVar5 + 6) >> 9;
      if (*(char *)(lVar5 + 3) == '\0') {
        uVar4 = (int)uVar4 >> 1;
      }
      *(char *)(lVar5 + 7) = (char)uVar4 + *(char *)(lVar5 + 7);
      iVar3 = ((int)(*(byte *)(lVar5 + 6) + uVar4) >> 1) - (uint)*(byte *)(lVar5 + 5);
      if ((iVar3 < 1) || (0xfe < *(byte *)(lVar5 + 5))) {
        if ((iVar3 < 0) && (*(char *)(lVar5 + 5) != '\0')) {
          *(char *)(lVar5 + 5) = *(char *)(lVar5 + 5) + -1;
        }
      }
      else {
        *(char *)(lVar5 + 5) = *(char *)(lVar5 + 5) + '\x01';
      }
    }
    lVar5 = lVar5 + 0x1c;
  }
  return;
}


// ===== TownConquest @ 00011f1c

/* A random town attacks another (not the mission's town while a mission
   runs) of a nation it is at war with, when its garrison is more than
   twice as large and the towns are less than 150 apart.
   [source: monthly.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void TownConquest(void)

{
  ulong j;
  ulong uVar1;
  int i;
  int iVar2;
  int iVar3;
  
  if (gTownCount == 0) {
    j = 0;
  }
  else {
    j = XbiosRandom();
    j = (j & 0xffff) % (ulong)gTownCount;
  }
  do {
    iVar3 = (int)(char)gMission.fromTown;
    if (gTownCount == 0) {
      i = 0;
    }
    else {
      uVar1 = XbiosRandom();
      i = (int)((uVar1 & 0xffff) % (ulong)gTownCount);
    }
  } while ((i == iVar3) && (gMission.type != MISSION_NONE));
  if ((gNationMatrix[(int)(uint)gCityData.cities[j].nation][(int)(uint)gCityData.cities[i].nation]
       == RELATION_WAR) &&
     ((uint)gCityData.cities[i].soldiers10 << 1 < (uint)gCityData.cities[j].soldiers10)) {
    if (gCityData.cities[j].x < gCityData.cities[i].x) {
      iVar3 = -((uint)gCityData.cities[j].x - (uint)gCityData.cities[i].x);
    }
    else {
      iVar3 = (uint)gCityData.cities[j].x - (uint)gCityData.cities[i].x;
    }
    if (gCityData.cities[j].y < gCityData.cities[i].y) {
      iVar2 = -((uint)gCityData.cities[j].y - (uint)gCityData.cities[i].y);
    }
    else {
      iVar2 = (uint)gCityData.cities[j].y - (uint)gCityData.cities[i].y;
    }
    if (((uint)(iVar3 + iVar2) < 0x96) && (i != gCurrentCityIndex)) {
      gCityData.cities[i].nation = gCityData.cities[j].nation;
      NewGovernor(gCityData.cities + i);
      AddLogEntry(LOG_TOWN_CONQUERED,(uint)gCityData.cities[j].nation + i * 4);
    }
  }
  return;
}


// ===== DiplomacyEvent @ 00012074

/* Moves the relation of two random nations one step towards war or
   alliance. A new alliance (above peace) brings an amnesty: your reputation
   with the first nation rises to at least -3.
   [source: monthly.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short DiplomacyEvent(void)

{
  int iVar1;
  uint param;
  uint uVar2;
  int iVar3;
  ulong uVar4;
  uint uVar5;
  short extraout_D0w;
  ulong uVar6;
  
  if (gMainTables.diplomacyVolatility == 0) {
    uVar5 = 0;
  }
  else {
    uVar6 = (ulong)gMainTables.diplomacyVolatility;
    uVar4 = XbiosRandom();
    uVar5 = (uint)((uVar4 & 0xffff) % uVar6);
  }
  if (uVar5 < 0x1c) {
    param = uVar5 & 3;
    uVar2 = (int)uVar5 >> 2 & 3;
    if (param != uVar2) {
      iVar3 = ((int)uVar5 >> 3 & 2U) - 1;
      if ((char)gNationMatrix[(int)param][(int)uVar2] != iVar3) {
        iVar1 = iVar3 + (char)gNationMatrix[(int)param][(int)uVar2];
        gNationMatrix[(int)uVar2][(int)param] = (Relation8)iVar1;
        gNationMatrix[(int)param][(int)uVar2] = (Relation8)iVar1;
        if ((iVar1 != 0) || (iVar3 != -1)) {
          uVar4 = CONCAT22(iVar1 + 0x11,uVar5) & 0xffff000f;
          AddLogEntry((LogType)(uVar4 >> 0x10),(short)uVar4);
          if (iVar1 < 1) {
            return iVar1;
          }
          AddLogEntry(LOG_AMNESTY,param);
          if (gReputation[(int)param] < -3) {
            gReputation[(int)param] = -3;
            return -3;
          }
          return extraout_D0w;
        }
      }
    }
    uVar5 = 0;
  }
  return uVar5;
}


// ===== NewGovernor @ 000121a8

/* A new governor: the town's attitude is reset, the daughter (unless
   married) and the portrait variants are drawn again.
   [source: monthly.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void NewGovernor(City *city)

{
  int iVar2;
  ulong uVar1;
  
  iVar2 = (int)((long)(city[-0x20ff].name + 4) / 0x1c);
  city->attitude = 0;
  if ((city->daughter & DAUGHTER_MARRIED) == 0) {
    uVar1 = XbiosRandom();
    city->daughter = (DaughterFlags8)uVar1 & 0xf;
  }
  gPortraitVariants[iVar2][3] = 0;
  gPortraitVariants[iVar2][2] = 0;
  gPortraitVariants[iVar2][1] = 0;
  gPortraitVariants[iVar2][0] = 0;
  return;
}


// ===== TownEvent @ 00012214

/* An event in a random town: the garrison halves, prosperity, an epidemic,
   a new governor or a lost treasury. The town becomes unknown again.
   [source: monthly.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void TownEvent(void)

{
  byte *pbVar1;
  int iVar2;
  City *city;
  uint uVar3;
  ulong uVar4;
  ulong uVar5;
  int iVar6;
  
  uVar4 = XbiosRandom();
  uVar3 = (uint)uVar4 & 0x3f;
  if ((int)uVar3 < gTownCount) {
    city = gCityData.cities + (int)uVar3;
    do {
      uVar5 = XbiosRandom();
      iVar6 = (int)((uVar5 & 0xffff) % 5);
      iVar2 = iVar6 + 0xb;
      if ((iVar2 != 0xe) || (gMission.type == MISSION_NONE)) break;
    } while (uVar3 == (int)(char)gMission.fromTown);
    uVar4 = CONCAT22(iVar2,(uint)uVar4) & 0xffff003f;
    AddLogEntry((LogType)(uVar4 >> 0x10),(short)uVar4);
    city->flags = city->flags &
                  (CITY_OVERLAND|CITY_FOOD_DEAR|CITY_GOODS_DEAR|CITY_CARGO2_DEAR|CITY_FOOD_CHEAP|
                   CITY_GOODS_CHEAP|CITY_CARGO2_CHEAP);
    switch(iVar6) {
    case 0:
      gCityData.cities[(int)uVar3].soldiers10 = gCityData.cities[(int)uVar3].soldiers10 >> 1;
      break;
    case 1:
      if (gCityData.cities[(int)uVar3].prosperity < 0xbf) {
        pbVar1 = &gCityData.cities[(int)uVar3].prosperity;
        *pbVar1 = *pbVar1 + 0x40;
      }
      else {
        gCityData.cities[(int)uVar3].prosperity = 0xff;
      }
      if (gCityData.cities[(int)uVar3].gold1000 < 0xf3) {
        pbVar1 = &gCityData.cities[(int)uVar3].gold1000;
        *pbVar1 = *pbVar1 + 0xc;
      }
      else {
        gCityData.cities[(int)uVar3].gold1000 = 0xff;
      }
      break;
    case 2:
      gCityData.cities[(int)uVar3].soldiers10 = gCityData.cities[(int)uVar3].soldiers10 >> 1;
      gCityData.cities[(int)uVar3].citizens100 = gCityData.cities[(int)uVar3].citizens100 >> 1;
      break;
    case 3:
      NewGovernor(city);
      break;
    case 4:
      gCityData.cities[(int)uVar3].gold1000 = 0;
      pbVar1 = &gCityData.cities[(int)uVar3].prosperity;
      *pbVar1 = *pbVar1 - (gCityData.cities[(int)uVar3].prosperity >> 2);
    }
  }
  return;
}


// ===== MoveVillains @ 00012332

/* Each active evil Spaniard moves to the best town of his nation without
   a villain within a random radius: far from where you raised the alarm,
   friendly, and with a large garrison for its gold.
   BUG: (gold1000 - soldiers10) is shifted unsigned, so a town with more
   soldiers than gold scores about -8400 and is never chosen.
   [source: monthly.c]
   ---- analysis note:
   Monthly (MonthlyUpdate): each active villain (gVillains) moves to the best town of its nation
   that has no
   villain, within |dx| + |dy| < r * r of its town, r = Random() % (gDifficulty + 5).
   Score = dist(town, gNationAlertTown[nation]) + 4 * attitude - (gold1000 - soldiers10) / 8 - 255:
   villains move away
   from where you raised the alarm, towards friendly towns whose garrison is large for their gold (r
   is drawn
   per candidate). BUG: the gold - soldiers term is an unsigned word shift, so a town with
   soldiers10 > gold1000
   scores about -8400 and is never chosen. On a move the trail shifts
   (trail[-1] = town becomes trail[0]) and villainPresent follows. A villain with no candidate
   stays.
   Game rules, see analysis/game_rules.md */

void MoveVillains(void)

{
  int dx;
  ulong uVar1;
  int radius;
  uint uVar2;
  int dy;
  uint townIndex;
  int i;
  Villain *villain;
  City *city;
  uint bestTown;
  int bestScore;
  
  villain = gVillains;
  for (i = 0; i < 4; i = i + 1) {
    if (villain->nationPlus1 != 0) {
      bestScore = -999;
      bestTown = (uint)villain->town;
      city = gCityData.cities;
      for (townIndex = 0; (int)townIndex < gTownCount; townIndex = townIndex + 1) {
        if ((villain->nationPlus1 - 1 == (uint)city->nation) && (city->villainPresent == 0)) {
          uVar2 = villain->town & 0x3f;
          if (city->y < gCityData.cities[uVar2].y) {
            dy = -((uint)city->y - (uint)gCityData.cities[uVar2].y);
          }
          else {
            dy = (uint)city->y - (uint)gCityData.cities[uVar2].y;
          }
          if (city->x < gCityData.cities[uVar2].x) {
            dx = -((uint)city->x - (uint)gCityData.cities[uVar2].x);
          }
          else {
            dx = (uint)city->x - (uint)gCityData.cities[uVar2].x;
          }
          if (gDifficulty == 0xfffb) {
            radius = 0;
          }
          else {
            uVar2 = (uint)gDifficulty;
            uVar1 = XbiosRandom();
            radius = (int)((uVar1 & 0xffff) % (ulong)(uVar2 + 5));
          }
          if (dy + dx < radius * radius) {
                    /* BUG: lsr.w - soldiers10 > gold1000 wraps to ~8000 and the town can never win
                        */
                    /* (&0x3E4E5)[nationPlus1] = gNationAlertTown[nation]. Score = dist(town, alert
                       town) + 4 * attitude
                       - (gold1000 - soldiers10) / 8 - 255: villains prefer towns far from where you
                       raised the alarm. */
            uVar2 = (uint)(byte)(&gNationAlertTownBy1)[villain->nationPlus1];
            if (city->y < gCityData.cities[(int)uVar2].y) {
              dy = -((uint)city->y - (uint)gCityData.cities[(int)uVar2].y);
            }
            else {
              dy = (uint)city->y - (uint)gCityData.cities[(int)uVar2].y;
            }
            if (city->x < gCityData.cities[(int)uVar2].x) {
              dx = -((uint)city->x - (uint)gCityData.cities[(int)uVar2].x);
            }
            else {
              dx = (uint)city->x - (uint)gCityData.cities[(int)uVar2].x;
            }
            dy = -(((((uint)city->gold1000 - (uint)city->soldiers10 >> 3) + city->attitude * -4) -
                   (dy + dx)) + 0xff);
            if (bestScore < dy) {
              bestTown = townIndex;
              bestScore = dy;
            }
          }
        }
        city = city + 1;
      }
      if ((villain->town & 0x3f) != bestTown) {
        for (dy = 3; -1 < dy; dy = dy + -1) {
                    /* trail shift i = 3..0: trail[i] = trail[i - 1]; trail[-1] is town (+3), so the
                       old town -> trail[0] */
          villain->trail[dy] = villain->trail[(long)dy + -1];
        }
        villain->town = (byte)bestTown;
        gCityData.cities[villain->trail[0] & 0x3f].villainPresent = 0;
        gCityData.cities[villain->town & 0x3f].villainPresent = 1;
      }
    }
    villain = villain + 1;
  }
  return;
}


// ===== AdvanceTreasureRoute @ 00012574

/* Moves the treasure fleet or the silver train one or two stops on along
   its route, skipping towns that are not Spanish. The town reached gains
   10 prosperity; the treasure fleet takes three quarters of its gold.
   *pos = the stop, *town = the town or -1 at the end of the route.
   [source: monthly.c]
   ---- analysis note:
   Moves the treasure fleet / silver train: next stop = step + 1 or + 2 (random) along route
   (town indices, up to 15), skipping non-Spanish towns; that town gains 10 prosperity, and for the
   treasure fleet
   (pos == 0x3E4C5) its gold1000 is quartered. *pos = the stop, *town = the town or -1 at the end.
   Game rules, see analysis/game_rules.md */

void AdvanceTreasureRoute(byte *pos,byte *town,char *route,short step)

{
  ulong uVar1;
  City *city;
  short townIdx;
  int stop;
  
  while( true ) {
    uVar1 = XbiosRandom();
    stop = step + ((uint)uVar1 & 1) + 1;
    *pos = (byte)stop;
    if (0xe < stop) break;
    townIdx = (short)route[stop];
    city = gCityData.cities + townIdx;
    if (gCityData.cities[townIdx].nation != NATION_SPAIN) {
      step = step + 1;
    }
    if ((gCityData.cities[townIdx].nation == NATION_SPAIN) || (townIdx == -1)) goto LAB_000125e0;
  }
  townIdx = -1;
LAB_000125e0:
  if (townIdx != -1) {
    if (city->prosperity < 0xf5) {
      city->prosperity = city->prosperity + 10;
    }
    else {
      city->prosperity = 0xff;
    }
    if (pos == &gTreasureFleetRoutePos) {
      city->gold1000 = city->gold1000 / 4;
    }
  }
  *town = (byte)townIdx;
  return;
}


// ===== MonthlyUpdate @ 0001262a

/* The monthly update, with the date shown in a caption box at
   (boxX, boxY) for at least 60 VBLs.
   [source: monthly.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void MonthlyUpdate(short boxX,short boxY)

{
  ulong uVar1;
  char cVar2;
  char *pcVar3;
  Handle h;
  schar sVar4;
  uint step;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  char monthName [16];
  Handle caption;
  long startVbl;
  
  startVbl = gVblCount;
  VerifyLoaderVectors_B();
  iVar5 = gYearsInEra + (uint)gEra * 0x14 + gMonth / 0xc + 0x618;
  pcVar3 = FormatIndString(monthName,CSTL_MONTHS_SHORT,gMonth % 0xc);
  uVar6 = (undefined2)((ulong)pcVar3 >> 0x10);
  uVar7 = SUB42(pcVar3,0);
  h = GetCStr(CSTR_FMT_INDENT_NAME_NUMBER);
  h = FormatHandle(h,uVar6,uVar7,iVar5);
  HLock(h);
  DrawCaptionBox(*h,boxX,boxY);
  DisposeHandle(h);
  gPersonalGold10 = (uint)(gLand50Acres >> 1) + gPersonalGold10;
  cVar2 = gDiscontent + '\x01';
  if (0x7fff < gParty.gold10) {
    cVar2 = gDiscontent + '\x02';
  }
  gDiscontent = cVar2;
  gFame = gFame - (gFame >> 3);
  iVar5 = 0;
  do {
    if (3 < iVar5) {
      TownGrowth();
      TownConquest();
      DiplomacyEvent();
      TownEvent();
      MoveVillains();
      if (9 - (gEra & 1) == gMonth) {
        step = 0xffff;
      }
      else {
        step = (uint)gTreasureFleetRoutePos;
      }
      AdvanceTreasureRoute(&gTreasureFleetRoutePos,&gTreasureFleetTown,(char *)&gCityData,step);
      if (3 - (gEra & 1) == gMonth) {
        step = 0xffff;
      }
      else {
        step = (uint)gSilverTrainRoutePos;
      }
      AdvanceTreasureRoute
                (&gSilverTrainRoutePos,&gSilverTrainTown,(char *)gCityData.silverTrainRoute,step);
      while (uVar1 = gVblCount, uVar1 < startVbl + 0x3cU) {
        AnimateScenes();
      }
      return;
    }
    if (gReputation[iVar5] < 'e') {
      if (gReputation[iVar5] < -100) {
        sVar4 = -100;
        goto LAB_00012748;
      }
    }
    else {
      sVar4 = 'd';
LAB_00012748:
      gReputation[iVar5] = sVar4;
    }
    iVar5 = iVar5 + 1;
  } while( true );
}


// ===== DrawCaptionBox @ 0001280e

/* s centred in an 80 x 22 framed box at (x, y).
   [source: monthly.c]
   ---- analysis note:
   s centred in an 80 x 22 framed box at (x, y) (MonthlyUpdate's date). */

void DrawCaptionBox(char *s,short x,short y)

{
  short sVar1;
  int byteCount;
  int v;
  Rect rect;
  
  rect.left = x;
  rect.top = y;
  rect.right = x + 80;
  rect.bottom = y + 22;
  StopAnimsInRect(&rect);
  FillRectColor(&rect,gThePort->bkColor);
  sVar1 = RandomFrameStyle();
  DrawWindowFrame(&rect,sVar1);
  v = rect.bottom + -8;
  byteCount = strlen(s);
  sVar1 = TextWidth(s,0,byteCount);
  MoveTo((x - sVar1 / 2) + 40,v);
  DrawCString(s);
  return;
}


// ===== GovernorWarNews @ 000128be

/* The governor's news: the nations at peace and at war with his own,
   and whether he will reward attacks on his enemies.
   [source: governor.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void GovernorWarNews(void)

{
  char *pcVar1;
  Handle newsText;
  int len;
  Handle partText;
  short closing;
  undefined2 uVar2;
  undefined2 uVar3;
  CStListId CVar4;
  char *pcVar5;
  char buf [32];
  char fmt [32];
  char adj1 [16];
  char adj2 [16];
  char adj3 [24];
  char conj [8];
  Handle part;
  Handle text;
  short enemies [3];
  short allies [3];
  short enemyCount;
  short allyCount;
  short i;
  int lineNo;
  
  enemyCount = 0;
  allyCount = 0;
  pcVar5 = gPlayerName;
  pcVar1 = FormatIndString(buf,CSTL_RANK_TITLES,(uint)gRank[(int)gCityNation]);
  uVar2 = (undefined2)((ulong)pcVar1 >> 0x10);
  uVar3 = SUB42(pcVar1,0);
  pcVar1 = FormatIndString(fmt,CSTL_GOVERNOR_WAR_NEWS,WAR_NEWS_GREETING);
  newsText = FormatCString(pcVar1,uVar2,uVar3,pcVar5);
  for (i = 0; i < 4; i = i + 1) {
    if (gNationMatrix[(int)gCityNation][i] == RELATION_ALLIANCE) {
      allies[allyCount] = i;
      allyCount = allyCount + 1;
    }
    else if (gNationMatrix[(int)gCityNation][i] == RELATION_WAR) {
      enemies[enemyCount] = i;
      enemyCount = enemyCount + 1;
    }
  }
  if (allyCount == 0) {
    conj[0] = '\0';
  }
  else {
    FormatIndString(buf,CSTL_GOVERNOR_WAR_NEWS,WAR_NEWS_ALLIED);
    lineNo = allyCount + 2;
    CVar4 = CSTL_GOVERNOR_WAR_NEWS;
    len = strlen(buf);
    FormatIndString(buf + len,CVar4,lineNo);
    if (allyCount == 3) {
      pcVar1 = FormatIndString(adj3,CSTL_NATION_ADJ,allies[2]);
    }
    else {
      pcVar1 = (char *)0x0;
    }
    if (allyCount < 2) {
      uVar2 = 0;
      uVar3 = 0;
    }
    else {
      pcVar5 = FormatIndString(adj2,CSTL_NATION_ADJ,allies[1]);
      uVar2 = (undefined2)((ulong)pcVar5 >> 0x10);
      uVar3 = SUB42(pcVar5,0);
    }
    pcVar5 = FormatIndString(adj1,CSTL_NATION_ADJ,allies[0]);
    partText = FormatCString(buf,(int)((ulong)pcVar5 >> 0x10),(int)pcVar5,uVar2,uVar3,pcVar1);
    AppendHandleToString(newsText,partText);
    DisposeHandle(partText);
    FormatIndString(conj,CSTL_GOVERNOR_WAR_NEWS,WAR_NEWS_AND);
  }
  if (enemyCount != 0) {
    FormatIndString(buf,CSTL_GOVERNOR_WAR_NEWS,WAR_NEWS_AT_WAR);
    lineNo = enemyCount + 2;
    CVar4 = CSTL_GOVERNOR_WAR_NEWS;
    len = strlen(buf);
    FormatIndString(buf + len,CVar4,lineNo);
    if (enemyCount == 3) {
      pcVar1 = FormatIndString(adj3,CSTL_NATION_ADJ,enemies[2]);
    }
    else {
      pcVar1 = (char *)0x0;
    }
    if (enemyCount < 2) {
      uVar2 = 0;
      uVar3 = 0;
    }
    else {
      pcVar5 = FormatIndString(adj2,CSTL_NATION_ADJ,enemies[1]);
      uVar2 = (undefined2)((ulong)pcVar5 >> 0x10);
      uVar3 = SUB42(pcVar5,0);
    }
    pcVar5 = FormatIndString(adj1,CSTL_NATION_ADJ,enemies[0]);
    partText = FormatCString(buf,conj,(int)((ulong)pcVar5 >> 0x10),(int)pcVar5,uVar2,uVar3,pcVar1);
    AppendHandleToString(newsText,partText);
    DisposeHandle(partText);
  }
  if ((enemyCount == 0) || (gReputation[(int)gCityNation] < '\x02')) {
    closing = WAR_NEWS_END;
  }
  else {
    closing = WAR_NEWS_DESTROY;
  }
  pcVar1 = FormatIndString(buf,CSTL_GOVERNOR_WAR_NEWS,closing);
  AppendCStringToHandle(newsText,pcVar1);
  if (enemyCount + allyCount == 0) {
    gWrapWidth = 208;
    ShowCStrWindow(24,16,CSTR_CONVERSE_GOVERNOR_ABOUT_VARIOUS);
  }
  else {
    HLock(newsText);
    gWrapWidth = 208;
    ShowTextWindow(8,8,*newsText);
  }
  WaitClickToContinue(64,176);
  DisposeHandle(newsText);
  return;
}


// ===== LostRelativeNews @ 00012c0c

/* After a promotion, while a villain slot is free: a new evil Spaniard
   holds one of your lost relatives. He starts in a random Spanish town,
   from a villain group not yet in use.
   [source: governor.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short LostRelativeNews(void)

{
  undefined4 in_D0;
  uint uVar2;
  ulong uVar1;
  int townThenId;
  Villain *villain;
  short asStackY_10090 [32755];
  ushort freeCount;
  short freeNations [4];
  char relative [128];
  short i;
  short townOrId;
  
  freeCount = 0;
  uVar2 = (uint)CONCAT31((int3)((ulong)in_D0 >> 8),gVillains[3].nationPlus1);
  if (gVillains[3].nationPlus1 == 0) {
    gNameListSel = gNameListSel + 3 & 3;
    for (i = 0; i < 4; i = i + 1) {
      freeNations[i] = 1;
    }
    villain = gVillains;
    for (i = 0; i < 4; i = i + 1) {
      if (villain->nationPlus1 != 0) {
        freeNations[villain->id >> 3] = 0;
      }
      villain = villain + 1;
    }
    for (i = 0; i < 4; i = i + 1) {
      if (freeNations[i] != 0) {
        freeNations[(int)freeCount] = i;
        freeCount = freeCount + 1;
      }
    }
    for (villain = gVillains; villain->nationPlus1 != 0; villain = villain + 1) {
    }
    do {
      if (gTownCount == 0) {
        townThenId = 0;
      }
      else {
        uVar1 = XbiosRandom();
        townThenId = (int)((uVar1 & 0xffff) % (ulong)gTownCount);
      }
    } while (gCityData.cities[townThenId].nation != NATION_SPAIN);
    villain->nationPlus1 = 1;
    villain->town = (byte)townThenId;
    for (i = 0; i < 4; i = i + 1) {
      villain->trail[i] = (char)gTownCount + 1;
    }
    if (freeCount == 0) {
      uVar1 = 0;
    }
    else {
      uVar1 = XbiosRandom();
      uVar1 = (uVar1 & 0xffff) % (ulong)freeCount;
    }
    townThenId = freeNations[uVar1];
    uVar1 = XbiosRandom();
    townThenId = townThenId * 8 + ((uint)uVar1 & 7);
    villain->id = (byte)townThenId;
    villain->unused2 = 6;
    ClearScreen();
    DrawPicture(144,88,ANIM_SPANIARD);
    FormatIndString(relative,CSTL_RELATIVES,(uint)gLostRelative);
    gWrapWidth = 240;
    ShowCStrWindowFormatted
              (8,8,CSTR_I_RECENTLY_HAD_NEWS,(int)((ulong)relative >> 0x10),(int)relative,townThenId,
               relative);
    WaitClickToContinue(64,176);
    gWrapWidth = 112;
    ShowCStrWindowFormatted
              (8,80,CSTR_HE_WAS_LAST_SEEN,(long)(int)(uint)villain->town * 0x1c + 0x39be0);
    WaitClickToContinue(64,176);
    AddLogEntry(LOG_VILLAIN,(uint)villain->town | (int)((long)&villain[-0x75f5].unused2 / 8) << 6);
    uVar2 = gNameListSel + 1 & 3;
    gNameListSel = (byte)uVar2;
  }
  return uVar2;
}


// ===== DeliverPirates @ 00012e76

/* Pirates of the governor's nation held prisoner earn reputation.
   [source: governor.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md
   Decompiler artifact: the reputation reward uses the prisoner's rank from the byte read BEFORE the
   slot is cleared (rank/2 + 1); Ghidra shows it as a read of gPrisoners[i].rank after the clear. */

void DeliverPirates(void)

{
  CaptainId CVar1;
  int i;
  CaptainId *prisoner;
  
  for (i = 0; i < 8; i = i + 1) {
    CVar1 = gPrisoners[i];
    if ((gPrisoners[i].pirate != 0) && ((int)((int)(char)CVar1 & 0x7fU) >> 5 == gCityNation)) {
      prisoner = gPrisoners + i;
      prisoner->rank = 0;
      prisoner->pirate = 0;
      prisoner->nation = 0;
      prisoner->name = 0;
      gReputation[(int)gCityNation] =
           (char)((ulong)(long)(int)gPrisoners[i].rank / 2) + '\x01' + gReputation[(int)gCityNation]
      ;
      gWrapWidth = 112;
      ShowCStrWindowFormatted(8,96,CSTR_SO_BROUGHT_ME_DESPICABLE,(int)(char)CVar1 & 0x7f);
      WaitClickToContinue(64,176);
    }
  }
  return;
}


// ===== Promote @ 00012f14

/* A promotion when the reputation reaches rank * rank + 2 for the next
   rank; the surplus plus the town's attitude is granted as land.
   [source: governor.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short Promote(void)

{
  char *pcVar1;
  uint uVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  char nationAdj [32];
  char title [96];
  short surplus;
  ushort newRank;
  int surplusThenAcres;
  
  uVar2 = gRank[(int)gCityNation] + 1;
  surplusThenAcres = (int)gReputation[(int)gCityNation] - (uVar2 * uVar2 + 2);
  if ((surplusThenAcres < 0) || (9 < uVar2)) {
    uVar2 = 0;
  }
  else {
    gRank[(int)gCityNation] = (Rank)uVar2;
    gReputation[(int)gCityNation] = gReputation[(int)gCityNation] - (char)surplusThenAcres;
    ClearScreen();
    PreloadResource(RT_ANIM,ANIM_AWARD);
    PreloadResource(RT_CSTR,CSTR_GOVERNOR_PRESENTS_ELABORATELY_WRITTEN);
    PreloadResource(RT_CSTR,CSTR_I_SHALL_ALSO_GRANT);
    SelectSound(TUNE_GROUP_HONOURS,1);
    DrawPictureEx(136,72,ANIM_AWARD,(uint)gTownPortraitVariants[2],(uint)gTownPortraitVariants[3]);
    AddLogEntry(LOG_PROMOTED,uVar2 + gCityNation * 0x40);
    gWrapWidth = 256;
    pcVar1 = FormatIndString(title,CSTL_RANK_TITLES,uVar2);
    uVar3 = (undefined2)((ulong)pcVar1 >> 0x10);
    uVar4 = SUB42(pcVar1,0);
    pcVar1 = FormatIndString(nationAdj,CSTL_NATION_ADJ,gCityNation);
    ShowCStrWindowFormatted
              (8,8,CSTR_GOVERNOR_PRESENTS_ELABORATELY_WRITTEN,(int)((ulong)pcVar1 >> 0x10),
               (int)pcVar1,uVar3,uVar4);
    PlaySelectedSound(TUNE_GROUP_KEEP,-1);
    WaitClickToContinue(64,176);
    surplusThenAcres = gCurrentCity->attitude + surplusThenAcres;
    if (0 < surplusThenAcres) {
      gLand50Acres = (char)surplusThenAcres + gLand50Acres;
      gWrapWidth = 112;
      ShowCStrWindowFormatted(8,80,CSTR_I_SHALL_ALSO_GRANT,surplusThenAcres * 0x32);
      WaitClickToContinue(64,176);
    }
    uVar2 = (uint)gLostRelative;
    if ((gLostRelative < 4) && ((gGameFlags & GF_FAMOUS_EXPEDITION) == GF_NONE)) {
      uVar2 = LostRelativeNews();
    }
  }
  return uVar2;
}


// ===== OfferRansom @ 000130fe

/* A random prisoner's family offers a ransom of (rank + 1) * 50 * (1..3).
   [source: governor.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short OfferRansom(void)

{
  CaptainId CVar1;
  uint uVar2;
  ulong rnd;
  int amount;
  int iVar3;
  CaptainId *prisoner;
  
  rnd = XbiosRandom();
  uVar2 = (uint)rnd & 7;
  prisoner = gPrisoners + (int)uVar2;
  CVar1 = *prisoner;
  iVar3 = 0;
  if (prisoner->rank != 0 || (prisoner->name != 0 || prisoner->nation != 0)) {
    rnd = XbiosRandom();
    amount = (prisoner->rank + 1) * 0x32 * ((int)((rnd & 0xffff) % 3) + 1);
    iVar3 = ShowCStrMenuFormatted(32,24,CSTR_S_FAMILY_WILL_PAY,(int)(char)CVar1 & 0x7f,amount);
    if (iVar3 == RANSOM_TAKE) {
      gParty.gold10 = amount + gParty.gold10;
      prisoner = gPrisoners + (int)uVar2;
      prisoner->rank = 0;
      prisoner->pirate = 0;
      prisoner->nation = 0;
      prisoner->name = 0;
      iVar3 = amount;
    }
  }
  return iVar3;
}


// ===== GovernorsDaughter @ 00013192

/* The governor's daughter. Once she is married or an informant she tells
   about the treasure fleet and the silver train. Otherwise her affection
   depends on the difficulty, your gold and rank, and her class; a proposal
   may lead to a duel with a rival and a wedding, or she becomes an
   informant.
   [source: governor.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short GovernorsDaughter(void)

{
  int opponent;
  char *pcVar1;
  Handle informText;
  uint extraout_D0w;
  uint uVar3;
  short sVar4;
  FightResult FVar5;
  ulong uVar2;
  undefined2 uVar6;
  undefined2 uVar7;
  Handle news;
  char buf [16];
  char fmt [240];
  short nameId;
  short choice;
  ushort affection;
  short daughterClass;
  ushort daughter;
  int cls;
  DaughterFlags8 daughterByte;
  
  daughterByte = gCurrentCity->daughter;
  cls = (int)(daughterByte & 0xc) >> 2;
  if ((daughterByte & 0xe0) == 0) {
    uVar3 = ((uint)gDifficulty + gPersonalGold10 / 499 + (uint)gRank[(int)gCityNation] * 2) /
            (cls + 1U);
    if ((uVar3 == 0) || (gMarried != 0)) {
      uVar3 = 0;
    }
    else {
      affection = uVar3 / 2;
      ClearScreen();
      DrawPictureEx(136,88,cls + ANIM_DAUGHT1,(uint)*gTownPortraitVariants,
                    (uint)gTownPortraitVariants[1]);
      GetLastPictureVariants(gTownPortraitVariants,gTownPortraitVariants + 1);
      if (gSpecialSkill == SKILL_CHARM) {
        affection = affection << 1;
      }
      gNameListSel = gNameListSel + 2 & 3;
      opponent = (gCurrentCityIndex & 3) * 8 + gCityNation * 0x20 + cls * 2 + 1;
      sVar4 = ShowCStrMenuFormatted(4,2,CSTR_GOVERNOR_INTRODUCES_HIS_YOUNG,opponent);
      if (sVar4 == DAUGHTER_PROPOSE) {
        if (affection < 4) {
          pcVar1 = FormatIndString(buf,CSTL_DIFFICULTY,(uint)gDifficulty);
          ShowCStrWindowFormatted
                    (8,8,affection / 2 + CSTR_WELL_WHAT_CHEEK_HRMMMPH,(int)((ulong)pcVar1 >> 0x10),
                     (int)pcVar1);
          WaitClickToContinue(96,176);
        }
        else {
          FormatIndString(buf,CSTL_RANK_TITLES,(uint)gRank[(int)gCityNation]);
          sVar4 = ShowCStrMenuFormatted
                            (8,8,CSTR_CAPTURED_MY_HEART_WOULD,(int)((ulong)buf >> 0x10),(int)buf,3,
                             0xe4fa);
          if ((sVar4 == HEART_FIGHT_DUEL) &&
             (FVar5 = Duel(ANIM_ALLEY,opponent,NATION_NONE,0), FVar5 == FIGHT_WON)) {
            ClearScreen();
            gMarried = (char)cls + 1;
            PreloadResource(RT_ANIM,ANIM_WEDDING);
            PreloadResource(RT_CSTR,CSTR_AMID_MERRIMENT_CELEBRATION_LOVELY);
            uVar2 = XbiosRandom();
            SelectSound(TUNE_GROUP_HONOURS,(uint)uVar2 & 1);
            DrawPicture(32,88,ANIM_WEDDING);
            ShowCStrWindow(16,8,CSTR_AMID_MERRIMENT_CELEBRATION_LOVELY);
            PlaySelectedSound(TUNE_GROUP_KEEP,-1);
            WaitClickToContinue(96,176);
            gCurrentCity->daughter = gCurrentCity->daughter | DAUGHTER_MARRIED;
            gCurrentCity->attitude = gCurrentCity->attitude + 2;
          }
        }
      }
      else {
        if (affection == 0) {
          uVar3 = 0;
        }
        else {
          uVar2 = XbiosRandom();
          uVar3 = (uint)((uVar2 & 0xffff) % (ulong)affection);
        }
        if (2 < uVar3) {
          gVisitFlags = gVisitFlags & 0xf7;
          ShowCStrWindow(8,8,CSTR_GOVERNORS_DAUGHTER_OVERWHELMED_CHARM);
          WaitClickToContinue(96,176);
          gCurrentCity->daughter = gCurrentCity->daughter | DAUGHTER_INFORMANT;
          gInformants = gInformants + 1;
        }
      }
      uVar3 = gNameListSel + 2 & 3;
      gNameListSel = (byte)uVar3;
    }
  }
  else {
    ClearScreen();
    DrawPictureEx(136,88,cls + ANIM_DAUGHT1,(uint)*gTownPortraitVariants,
                  (uint)gTownPortraitVariants[1]);
    GetLastPictureVariants(gTownPortraitVariants,gTownPortraitVariants + 1);
    pcVar1 = FormatIndString(buf,CSTL_INFORMANT_NEWS,((daughterByte & DAUGHTER_MARRIED) != 0) + 1);
    uVar6 = (undefined2)((ulong)pcVar1 >> 0x10);
    uVar7 = SUB42(pcVar1,0);
    pcVar1 = FormatIndString(fmt,CSTL_INFORMANT_NEWS,0);
    informText = FormatCString(pcVar1,uVar6,uVar7);
    HLock(informText);
    gWrapWidth = 272;
    ShowTextWindow(8,8,*informText);
    DisposeHandle(informText);
    WaitClickToContinue(96,176);
    ShowTreasureFleet();
    ShowSilverTrain();
    uVar3 = extraout_D0w;
  }
  return uVar3;
}


// ===== SellLetterOfMarque @ 000135c0

/* The governor offers a letter of marque for price; it clears the town's
   attitude and raises your reputation by 2 (to at most 2).
   [source: governor.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short SellLetterOfMarque(ushort price)

{
  CStListId listId;
  short sVar1;
  short paid;
  char *pcVar2;
  CStrId msgId;
  YesNo choice;
  char nationAdj [16];
  
  if (gReputation[(int)gCityNation] < '\0') {
    msgId = CSTR_THOUGH_OFFENDED_CROWN_WE;
    listId = CSTL_NATION_ADJ;
  }
  else {
    msgId = CSTR_OVER_DELICIOUS_DINNER_GOVERNOR;
    listId = CSTL_NATION_ADJ_ARTICLE;
  }
  FormatIndString(nationAdj,listId,gCityNation);
  sVar1 = ShowCStrMenuFormatted(4,40,msgId,(int)((ulong)nationAdj >> 0x10),(int)nationAdj,price);
  if (sVar1 == 0) {
    paid = PayGold(price);
    sVar1 = 0;
    if (paid != 0) {
      gCurrentCity->attitude = 0;
      pcVar2 = gReputation + (int)gCityNation;
      *pcVar2 = *pcVar2 + '\x02';
      sVar1 = (short)*pcVar2;
      if (2 < sVar1) {
        sVar1 = 2;
        gReputation[(int)gCityNation] = '\x02';
      }
    }
  }
  return sVar1;
}


// ===== Missions @ 0001366e

/* Missions: a running mission given here is judged (success raises the
   reputation with its nation and the town's attitude), or the governor
   offers a new one: a letter, documents, a pirate, a son or an escort
   (type 5 is never offered).
   [source: governor.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short Missions(void)

{
  ulong uVar1;
  int typeIndex;
  short sVar2;
  uint uVar3;
  LogType type_00;
  int tries;
  sbyte *psVar4;
  City *target;
  char relation;
  short targetIndex;
  short type;
  Relation8 rel;
  
  if (gMission.type == MISSION_NONE) {
    do {
      uVar1 = XbiosRandom();
      typeIndex = (int)((uVar1 & 0xffff) % 5);
      uVar3 = typeIndex + 1;
      for (tries = 0; tries < 10; tries = tries + 1) {
        if (gTownCount == 0) {
          targetIndex = 0;
        }
        else {
          uVar1 = XbiosRandom();
          targetIndex = (short)((uVar1 & 0xffff) % (ulong)gTownCount);
        }
        if (targetIndex != gCurrentCityIndex) {
          target = gCityData.cities + targetIndex;
          rel = gNationMatrix[(int)gCityNation][(int)(uint)gCityData.cities[targetIndex].nation];
          if ((uVar3 & 1) == 0) {
            if ((char)rel < '\0') break;
          }
          else if (((uVar3 == 3) &&
                   ((('\0' < (char)rel || (gCityData.cities[targetIndex].nation == gCityNation)) &&
                    ((target->flags & CITY_OVERLAND) == CITY_NONE)))) ||
                  ((uVar3 != 3 && (rel == RELATION_PEACE)))) break;
        }
      }
    } while (tries == 10);
    if ((((int)uVar3 <= (int)gReputation[(int)gCityNation] >> 2) && (uVar3 != 5)) &&
       (-1 < gCurrentCity->attitude)) {
      sVar2 = ShowCStrMenu(8,8,CSTR_I_URGENT_MISSION_GOVERNOR);
      if (sVar2 == MISSION_DECLINE) {
        return 1;
      }
      gMission.type = (MissionType)uVar3;
      gMission.fromTown = (byte)gCurrentCityIndex;
      gMission.targetTown = (byte)targetIndex;
      gMission.nation = (Nation8)gCityNation;
      gWrapWidth = 208;
      if (uVar3 == 3) {
        uVar1 = XbiosRandom();
        uVar3 = (uint)uVar1 & 3;
        gMission.pirate = (CaptainId)((byte)((uVar3 | gCityNation << 2) << 3) | 0x80);
        gWrapWidth = 112;
        ShowCStrWindowFormatted
                  (8,48,CSTR_PIRATE_AGAIN_ROAMING_SEAS,(int)(char)gMission.pirate,target->name);
        uVar3 = (int)(char)gMission.targetTown & 0x3fU | uVar3 << 6;
        type_00 = gCityNation << 6 | LOG_MISSION_PIRATE;
      }
      else {
        gWrapWidth = 112;
        ShowCStrWindowFormatted(8,48,typeIndex + CSTR_MUST_DELIVER_LETTER_MY,target->name);
        uVar3 = (uint)(char)gMission.targetTown;
        type_00 = typeIndex + LOG_ACCEPT_LETTER;
      }
      AddLogEntry(type_00,uVar3);
      sVar2 = WaitClickToContinue(64,176);
      return sVar2;
    }
  }
  else if ((char)gMission.fromTown == gCurrentCityIndex) {
    gWrapWidth = 272;
    if ((char)gMission.type < '\x01') {
      if (gMission.type == MISSION_PIRATE_CAUGHT) {
        ShowCStrWindowFormatted(8,8,CSTR_SO_BROUGHT_ME_DESPICABLE);
      }
      else {
        ShowCStrWindow(8,8,CSTR_I_AM_GREATLY_PLEASED);
      }
      gReputation[(int)(char)gMission.nation] = gReputation[(int)(char)gMission.nation] + '\x01';
      psVar4 = &gCityData.cities[(int)(char)gMission.fromTown].attitude;
      *psVar4 = gMission.type + *psVar4;
    }
    else {
      ShowCStrWindow(8,8,CSTR_I_AM_DISAPPOINTED_FAILED);
      gReputation[(int)gCityNation] = gReputation[(int)gCityNation] + -1;
      gCurrentCity->attitude = gCurrentCity->attitude + -1;
      AddLogEntry(LOG_MISSION_FAILED,0);
    }
    WaitClickToContinue(64,176);
    gMission.type = MISSION_NONE;
  }
  return 0;
}


// ===== VisitGovernor @ 000139ae

/* The governor's mansion: his portrait, the news, missions, rewards and
   promotions, then the daughter or a letter of marque, whose price is
   (4 - rep^3) * 20.
   [source: governor.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void VisitGovernor(void)

{
  long lVar1;
  int repReg;
  undefined2 uVar2;
  undefined2 uVar3;
  long price;
  short rep;
  
  gVisitFlags = gVisitFlags | VF_GOVERNOR_DONE;
  ClearScreen();
  lVar1 = (long)gCurrentCityIndex;
  gTownPortraitVariants = gPortraitVariants[lVar1];
  DrawPictureEx(136,88,ANIM_GOVERNOR,(uint)gPortraitVariants[lVar1][2],
                (uint)gPortraitVariants[lVar1][3]);
  GetLastPictureVariants(gTownPortraitVariants + 2,gTownPortraitVariants + 3);
  GovernorWarNews();
  CheckEvilSpaniardInTown();
  Missions();
  DeliverPirates();
  Promote();
  OfferRansom();
  repReg = (int)gReputation[(int)gCityNation];
  if (-4 < repReg) {
    uVar2 = 0;
    uVar3 = 0x14;
    lVar1 = lrmul((long)repReg,(long)repReg);
    lVar1 = lrmul((long)repReg,lVar1);
    lVar1 = lrmul(4 - lVar1,CONCAT22(uVar2,uVar3));
    if (lVar1 < 10) {
      GovernorsDaughter();
    }
    else {
      price._2_2_ = (ushort)lVar1;
      SellLetterOfMarque(price._2_2_);
    }
  }
  StopCurrentSound();
  return;
}


// ===== TravelMenu @ 00013ad2

/* The travel menu; it returns when "continue travels" (0) is chosen.
   Item 7 depends on where the party is: search for treasure on foot, save
   the game in port, divide the party at sea, rejoin the party met.
   [source: travel.c]
   ---- analysis note:
   Named: CStr 0x8a menu with date: continue travels, party status, personal status, ship's log,
   maps, cities, take sun sight, CSt# 33 extra (search/save game/divide/join party)
   Loops until choice 0 (continue travels), returns 0. gDisabledChoices: 0x10 (maps) unless a site
   has pieces,
   0x80 (divide party) at sea when gOtherParties[2] is in use or only one ship. Case 7 depends on
   the location kind. */

short TravelMenu(void)

{
  char *pcVar1;
  undefined4 *puVar2;
  char *pcVar3;
  short i;
  char kindItem [32];
  char month [32];
  LocationKind8 kind;
  ushort choice;
  int dayOfMonth;
  int year;
  undefined *switchD_00013c1e::switchdataD_00031c5c;
  
  choice = 0xffff;
  do {
    do {
      if (choice == TRAVEL_CONTINUE) {
        return TRAVEL_CONTINUE;
      }
      if ((gPartyLocation & LOC_IN_PORT) == LOC_AT_SEA) {
        if ((gPartyLocation & LOC_ON_FOOT) == LOC_AT_SEA) {
          if (gVoyageState.encounterParty == 0) {
            kind = KIND_AT_SEA;
          }
          else {
            kind = KIND_MET_PARTY;
          }
        }
        else {
          kind = KIND_ON_FOOT;
        }
      }
      else {
        kind = KIND_IN_PORT;
      }
      FormatIndString(kindItem,CSTL_PARTY_MENU,(uint)kind);
      ClearScreen();
      Setpalette((short *)gTravelMenuPalette);
      gDisabledChoices = 0x10;
      for (i = 0; i < 3; i = i + 1) {
        if (gHiddenSites[i].pieces != 0) {
          gDisabledChoices = 0;
        }
      }
      if ((kind == KIND_AT_SEA) && ((gOtherParties[2].shipCount != 0 || (gParty.shipCount == 1)))) {
        gDisabledChoices = gDisabledChoices | 0x80;
      }
      pcVar3 = kindItem;
      year = (uint)gEra * 0x14 + gYearsInEra + 0x618;
      dayOfMonth = gDay % 0x1e + 1;
      pcVar1 = FormatIndString(month,CSTL_MONTHS_SHORT,gDay / 0x1e);
      choice = ShowCStrMenuFormatted
                         (80,32,CSTR_FMT_DATE,pcVar1,dayOfMonth,year,(int)((ulong)pcVar3 >> 0x10),
                          (int)pcVar3);
    } while (TRAVEL_LOCATION < choice);
    puVar2 = (undefined4 *)
             ((long)&switchD_00013c1e::switchdataD_00031c5c + (long)(int)(choice << 2));
LAB_00013c1c:
                    /* WARNING: Switch is manually overridden */
    switch(*puVar2) {
    case 0x13adc:
      break;
    case 0x13c24:
      ShowPartyStatus();
      break;
    case 0x13c2e:
      ShowPersonalStatus();
      break;
    case 0x13c38:
      ShowShipsLog(LOG_PAGE_LOG);
      break;
    case 0x13c46:
      for (i = 0; i < 3; i = i + 1) {
        ShowTreasureMap(i);
      }
      break;
    case 0x13c66:
      CityInformationScreen();
      break;
    case 0x13c70:
      TakeSunSight();
      break;
    case 0x13c7a:
                    /* case 7: second table 0x31C4C [location kind]: 0 on foot SearchForTreasure, 1
                       in town save game,
                       2 at sea DivideParty, 3 another party met RejoinParty (item text
                       CSt#0x21[kind]) */
      if (KIND_MET_PARTY < kind) break;
      puVar2 = (undefined4 *)((long)&gTravelMenuKindCases + (long)(int)((uint)kind << 2));
      goto LAB_00013c1c;
    case 0x13c94:
                    /* kind 1 (in town): save the game */
      gSavedCityIndex = (byte)gCurrentCityIndex;
      SaveGameDialog();
      SetCursor(gCursors);
      break;
    case 0x13cb8:
                    /* kind 0 (on foot): search for treasure */
      SearchForTreasure();
      break;
    case 0x13cc2:
                    /* kind 2 (at sea): divide the party */
      DivideParty();
      break;
    case 0x13ccc:
                    /* kind 3 (another party met): rejoin it */
      RejoinParty();
    }
  } while( true );
}


// ===== ShowPartyStatus @ 00013cda

/* Party status: crew, cannon, gold, days of food, morale, cargo; the
   prisoners; the fleet.  Waits for a click.
   [source: travel.c]
   ---- analysis note:
   TravelMenu choice 1. CStr 0x8B: name, crew, cannon, gold10, food days ((foodTons << 8 | foodFrac)
   / crew,
   no zero check), morale CSt#10[clamp(morale / 4 + 1, 0, 3)], goods, cargo2. Prisoners window
   (CSt#0x82: header,
   [1] captain / [2] pirate per gPrisoners entry, plus gMissionPirate while gMission == -3). Fleet
   list
   (BuildShipListText 0x50) at (0xA8, 0x10). Waits for a click. */

void ShowPartyStatus(void)

{
  uint uVar1;
  uint uVar2;
  char *cargoText;
  short kind;
  Size size;
  int i;
  undefined2 uVar3;
  undefined2 uVar4;
  char buf [256];
  Handle prisoners;
  Handle text;
  CaptainId captive;
  uint food256;
  
  ComputeMorale();
  i = (int)gParty.morale / 4 + 1;
  if (3 < i) {
    i = 3;
  }
  if (i < 0) {
    i = 0;
  }
  food256 = CONCAT11(gParty.foodTons,gParty.foodFrac);
  gNextFrameStyle = 0xf;
  uVar1 = (uint)gParty.cargo2Tons;
  uVar3 = (undefined2)((ulong)gCargo2Name >> 0x10);
  uVar4 = SUB42(gCargo2Name,0);
  uVar2 = (uint)gParty.goodsTons;
  cargoText = FormatIndString(buf,CSTL_ATTITUDE,i);
  ShowCStrWindowFormatted
            (8,8,CSTR_PARTY_OF,gPlayerName,gParty.crew,(uint)gParty.cannon,gParty.gold10,
             food256 / gParty.crew,(int)((ulong)cargoText >> 0x10),(int)cargoText,uVar2,uVar3,uVar4,
             uVar1);
  prisoners = NewHandle(0);
  for (i = 0; i < 8; i = i + 1) {
    captive = gPrisoners[i];
    if ((int)(char)captive != 0) {
      food256 = (int)(char)captive & 0x7f;
      if (gPrisoners[i].pirate == 0) {
        kind = STATUS_HUNTER;
      }
      else {
        kind = STATUS_PIRATE;
      }
      cargoText = FormatIndString(buf,CSTL_STATUS_LISTS,kind);
      text = FormatCString(cargoText,food256);
      AppendHandleToString(prisoners,text);
      DisposeHandle(text);
    }
  }
  if (gMission.type == MISSION_PIRATE_CAUGHT) {
    i = (int)(char)gMission.pirate;
    cargoText = FormatIndString(buf,CSTL_STATUS_LISTS,STATUS_PIRATE);
    text = FormatCString(cargoText,i);
    AppendHandleToString(prisoners,text);
    DisposeHandle(text);
  }
  size = GetHandleSize(prisoners);
  if (size != 0) {
    FormatIndString(buf,CSTL_STATUS_LISTS,STATUS_PRISONERS);
    i = strlen(buf);
    PtrToHand(buf,&text,(long)i + 1);
    AppendHandleToString(text,prisoners);
    ShowTextWindowHandle(8,112,text);
    DisposeHandle(text);
  }
  DisposeHandle(prisoners);
  text = BuildShipListText(&gParty,CSTR_SHIPS);
  HLock(text);
  ShowTextWindow(168,16,*text);
  DisposeHandle(text);
  WaitClickToContinue(96,176);
  return;
}


// ===== ShowPersonalStatus @ 00013f48

/* Personal status: wife, standing with each nation, age, health, wealth,
   land, fame and difficulty.  Waits for a click.
   [source: travel.c]
   ---- analysis note:
   TravelMenu choice 2. CStr 0x8C (frame 3): married, standings (CStr 0x4E per nation England,
   France, Holland, Spain: CSt#9 + CSt#4[rank] or CSt#0x81 by reputation >= 2 / >= 0 / >= -3 /
   below),
   age gYearsInEra + 25, CSt#8[HealthLevel()], wealth gPersonalGold10, land gLand50Acres * 50,
   FameWord +
   CSt#7[gDifficulty]. Waits for a click. */

void ShowPersonalStatus(void)

{
  uint titleIndex;
  Handle cstr;
  char *titleThenLevel;
  char *nationThenFame;
  int acres;
  short listThenHealth;
  char *healthWord;
  uint i;
  undefined2 uVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  CStListId listId;
  char titleBuf [32];
  char fameBuf [32];
  char buf [192];
  Handle standings;
  Handle line;
  int age;
  uint nation;
  char rep;
  undefined2 wealth;
  
  standings = NewHandle(0);
  for (i = 1; (int)i < 5; i = i + 1) {
    nation = i & 3;
    titleIndex = (uint)gRank[(int)nation];
    if (titleIndex == 0) {
      rep = gReputation[(int)nation];
      if (rep < '\x02') {
        if (rep < '\0') {
          if (rep < -3) {
            titleIndex = 3;
          }
          else {
            titleIndex = 2;
          }
        }
        else {
          titleIndex = 1;
        }
      }
      else {
        titleIndex = 0;
      }
      listId = CSTL_GOVERNOR_STATUS;
    }
    else {
      listId = CSTL_RANK_TITLES;
    }
    FormatIndString(titleBuf,listId,titleIndex);
    titleThenLevel = titleBuf;
    nationThenFame = FormatIndString(buf,CSTL_NATION_ADJ,nation);
    cstr = GetCStr(CSTR_FMT_INDENT_NAME_PAIR);
    line = FormatHandle(cstr,nationThenFame,titleThenLevel);
    AppendHandleToString(standings,line);
    DisposeHandle(line);
  }
  gNextFrameStyle = 3;
  titleThenLevel = FormatIndString(buf,CSTL_DIFFICULTY,(uint)gDifficulty);
  nationThenFame = FameWord(fameBuf);
  acres = (uint)gLand50Acres * 0x32;
  wealth = gPersonalGold10;
  listThenHealth = HealthLevel();
  healthWord = FormatIndString(titleBuf,CSTL_HEALTH,listThenHealth);
  uVar5 = (undefined2)((ulong)healthWord >> 0x10);
  uVar6 = SUB42(healthWord,0);
  age = gYearsInEra + 0x19;
  uVar3 = (undefined2)((ulong)standings >> 0x10);
  uVar4 = SUB42(standings,0);
  if (gMarried == 0) {
    uVar1 = 0;
    uVar2 = 0;
  }
  else {
    cstr = GetCStr(CSTR_MARRIED);
    uVar1 = (undefined2)((ulong)cstr >> 0x10);
    uVar2 = SUB42(cstr,0);
  }
  ShowCStrWindowFormatted
            (72,16,CSTR_PERSONAL_STATUS,uVar1,uVar2,uVar3,uVar4,age,uVar5,uVar6,wealth,acres,
             nationThenFame,titleThenLevel);
  WaitClickToContinue(96,176);
  DisposeHandle(standings);
  return;
}


// ===== SearchForTreasure @ 000140e2

/* Three days of digging at the party's position: each site found there is
   dug up (SITE_TREASURE, SITE_RELATIVE, SITE_INCA) and
   cleared.  Nothing found: a window says so.
   [source: travel.c]
   ---- analysis note:
   TravelMenu 'search': three days (AdvanceDays 3), then every site with pieces at the party's x/y
   is dug up:
   0 pirate treasure (5..13) * 100 gold10, log 8; 1 lost relative rescued (CStr 0x136, 0x13A): Inca
   map piece
   (AddTreasureMapPiece 2), log 0x1A, gLostRelative++, all villains wiped; 2 Inca treasure 10000
   gold10, log 7.
   The site is cleared (pieces = 0). Nothing: CStr 0x13B. Returns 1 if found, else
   WaitClickToContinue's result. */

short SearchForTreasure(void)

{
  ulong uVar1;
  LogType logType;
  char relativeName [32];
  short variant;
  int site;
  int j;
  int v;
  int gold10;
  int found;
  
  found = 0;
  gold10 = 0;
  AdvanceDays(3,96,80);
  site = 0;
  do {
    if (2 < site) {
      if (found == 0) {
        ShowCStrWindow(32,56,CSTR_AFTER_THREE_DAYS_FRUITLESS);
        found = WaitClickToContinue(96,176);
      }
      return found;
    }
    if (((gHiddenSites[site].pieces == 0) || (gParty.x != gHiddenSites[site].x)) ||
       (gParty.y != gHiddenSites[site].y)) goto LAB_00014442;
    found = 1;
    switch(site) {
    case 0:
      uVar1 = XbiosRandom();
      SelectSound(TUNE_GROUP_GOOD_NEWS,(uint)uVar1 & 7);
      DrawPicture(16,72,ANIM_CHEST);
      uVar1 = XbiosRandom();
      gold10 = ((int)((uVar1 & 0xffff) % 9) + 5) * 100;
      PreloadResource(RT_CSTR,CSTR_MANY_YEARS_AGO_SPANISH);
      ShowCStrWindowFormatted(24,8,CSTR_DIGGING_UNCOVERS_CHEST_SOLID,gold10);
      PlaySelectedSound(TUNE_GROUP_KEEP,-1);
      WaitClickToContinue(96,176);
      logType = LOG_BURIED_TREASURE;
      goto LAB_00014416;
    case 1:
      SelectSound(TUNE_GROUP_TREASURE,(uint)gLostRelative);
      if ((gLostRelative == 1) || (gLostRelative == 2)) {
        variant = 1;
      }
      else {
        variant = 0;
      }
      DrawPictureEx(16,72,(gLostRelative & 1) + ANIM_REUNIONF,variant,variant);
      FormatIndString(relativeName,CSTL_RELATIVES,(uint)gLostRelative);
      ShowCStrWindowFormatted
                (24,8,CSTR_RESCUED_AFTER_YEARS_SEARCHING,(int)((ulong)relativeName >> 0x10),
                 (int)relativeName,(int)((ulong)relativeName >> 0x10),(int)relativeName);
      PlaySelectedSound(TUNE_GROUP_KEEP,-1);
      WaitClickToContinue(96,176);
      ShowCStrWindow(40,64,CSTR_MANY_YEARS_AGO_SPANISH);
      WaitClickToContinue(96,176);
      AddTreasureMapPiece(SITE_INCA);
      AddLogEntry(LOG_RELATIVE_FOUND,(uint)gLostRelative);
      gLostRelative = gLostRelative + 1;
      for (v = 0; v < 4; v = v + 1) {
        gVillains[v].nationPlus1 = 0;
        gVillains[v].town = (char)gTownCount + 1;
        for (j = 0; j < 4; j = j + 1) {
          gVillains[v].trail[j] = (char)gTownCount + 1;
        }
      }
      break;
    case 2:
      uVar1 = XbiosRandom();
      SelectSound(TUNE_GROUP_GOOD_NEWS,(uint)uVar1 & 7);
      DrawPicture(16,72,ANIM_CHEST);
      gold10 = 10000;
      ShowCStrWindow(24,8,CSTR_FOUND_LOST_INCA_TREASURE);
      PlaySelectedSound(TUNE_GROUP_KEEP,-1);
      WaitClickToContinue(96,176);
      logType = LOG_INCA_TREASURE;
LAB_00014416:
      AddLogEntry(logType,0);
    }
    gParty.gold10 = gold10 + gParty.gold10;
    gHiddenSites[site].pieces = 0;
    StopCurrentSound();
LAB_00014442:
    site = site + 1;
  } while( true );
}


// ===== FameWord @ 00014478

/* The fame word (cowardly .. infamous) into buf; returns buf.
   [source: travel.c]
   ---- analysis note:
   FormatIndString(buf, 6, clamp(gFame / 4 + 1, 0, 5)): the fame word (cowardly .. infamous);
   returns buf.
   Game rules, see analysis/game_rules.md */

char * FameWord(char *buf)

{
  char *pcVar1;
  short index;
  
  index = (int)gFame / 4 + 1;
  if (index < 0) {
    index = 0;
  }
  if (5 < index) {
    index = 5;
  }
  pcVar1 = FormatIndString(buf,CSTL_FAME_WORDS,index);
  return pcVar1;
}


// ===== ShowMSprCentered @ 000144c0

/* Draws the MSpr picture id centred on the screen, with its mask.
   [source: travel.c]
   ---- analysis note:
   Draws MSpr resource id centred on the screen: GetResource (LoadResource if purged),
   FixupMSprBaseAddr, image = the header bitmap, mask = the same bitmap at baseAddr + height *
   rowBytes (the mask
   plane follows the image). Destination left = 160 - right / 2 + left, top = 100 - height / 2 +
   top; clip
   (0,0)-(319,199), DrawSpriteMasked with the cursor hidden. Does nothing if the resource is
   missing. */

void ShowMSprCentered(MSprId id)

{
  ulong uVar1;
  ulong uVar2;
  MSprResource **mspr;
  Rect dstRect;
  BitMap mask;
  BitMap image;
  MSprResource **res;
  MSprResource *spr;
  
  mspr = (MSprResource **)GetResource(RT_MSPR,id);
  if (mspr != (MSprResource **)0x0) {
    if (*mspr == (MSprResource *)0x0) {
      LoadResource((Handle)mspr);
    }
    FixupMSprBaseAddr(mspr);
    spr = *mspr;
    mask.bounds.bottom = (spr->header).bounds.bottom;
    uVar1._0_2_ = (spr->header).bounds.top;
    uVar1._2_2_ = (spr->header).bounds.right;
    uVar2._0_2_ = (spr->header).rowBytes;
    uVar2._2_2_ = (spr->header).bounds.left;
    image.baseAddr = (spr->header).baseAddr;
    image.bounds._2_4_ = uVar1 & 0xffff;
    image._4_4_ = uVar2 & 0xffff0000;
    mask.bounds.top = image.bounds.top;
    mask.bounds.right = image.bounds.right;
    mask.rowBytes = image.rowBytes;
    mask.bounds.left = image.bounds.left;
    mask.baseAddr = image.baseAddr + mask.bounds.bottom * uVar2._0_2_;
    dstRect.left = uVar2._2_2_ + (160 - (int)uVar1._2_2_ / 2);
    dstRect.top = uVar1._0_2_ + (100 - mask.bounds.bottom / 2);
    dstRect.right = uVar2._2_2_ + uVar1._2_2_ + dstRect.left;
    dstRect.bottom = uVar1._0_2_ + mask.bounds.bottom + dstRect.top;
    image.bounds.bottom = mask.bounds.bottom;
    SetSpriteClipRect(0,0,319,199);
    HideCursor();
    DrawSpriteMasked(&image,&mask,&gThePort->portBits,(Point *)&dstRect,0);
    ShowCursor();
  }
  return;
}


// ===== ShowTreasureMap @ 000145d4

/* The treasure map of a site (SITE_...): the map around the site with the
   pieces found, the title and, once MAP_PIECE_TOWN is found, the nearest town.  Waits for a click.
   [source: travel.c]
   ---- analysis note:
   site 0 pirate treasure, 1 lost relative, 2 Inca treasure (gHiddenSites). Nothing if pieces == 0.
   Treasure-map tiles around (x - 4, y - 6), DrawScreenTiles(pieces & 0x1F) shows the pieces found,
   MSpr 0x14 / 0x15,
   title CSt#0x8C[site] ('Map to lost %s' for 1) and, once bit 4 is set, CSt#0x8C[4] 'Somewhere near
   %s' (town).
   Waits for a click, then restores the map tiles, palette and cursor. */

void ShowTreasureMap(HiddenSiteId site)

{
  long lVar1;
  char *pcVar2;
  int iVar3;
  Handle nearText;
  undefined2 uVar4;
  undefined2 uVar5;
  Handle text;
  char title [32];
  char buf [96];
  HiddenSite *rec;
  
  lVar1 = (long)(int)site;
  rec = gHiddenSites + lVar1;
  if (rec->pieces != 0) {
    SelectTileTable(0x3ea);
    ClearScreen();
    BuildMapView((gHiddenSites[lVar1].x - 4) * 64,(gHiddenSites[lVar1].y - 6) * 32);
    DrawScreenTiles(rec->pieces & 0x1f);
    SetCursor(gCursors + 1);
    if (site == SITE_RELATIVE) {
      ShowMSprCentered(MSPR_PERSON);
      pcVar2 = FormatIndString(title,CSTL_RELATIVES,(uint)gLostRelative);
      uVar4 = (undefined2)((ulong)pcVar2 >> 0x10);
      uVar5 = SUB42(pcVar2,0);
      pcVar2 = FormatIndString(buf,CSTL_TREASURE_MAP_TITLES,1);
      text = FormatCString(pcVar2,uVar4,uVar5);
    }
    else {
      ShowMSprCentered(MSPR_CHEST);
      FormatIndString(title,CSTL_TREASURE_MAP_TITLES,site);
      iVar3 = strlen(title);
      PtrToHand(title,&text,(long)iVar3 + 1);
    }
    if ((rec->pieces & 0x10) != 0) {
      lVar1 = (long)(int)(uint)gHiddenSites[lVar1].town * 0x1c + 0x39be0;
      pcVar2 = FormatIndString(buf,CSTL_TREASURE_MAP_TITLES,MAP_TITLE_NEAR_TOWN);
      nearText = FormatCString(pcVar2,(int)((ulong)lVar1 >> 0x10),(int)lVar1);
      AppendHandleToString(text,nearText);
      DisposeHandle(nearText);
    }
    gThePort->fgColor = COLOR_BLACK;
    gThePort->bkColor = COLOR_WHITE;
    ShowTextWindowHandle(0,0,text);
    DisposeHandle(text);
    gThePort->fgColor = COLOR_TEXT;
    gThePort->bkColor = COLOR_BACKGROUND;
    do {
      GetNextEventHotkeys(-1,&gEvent);
    } while (gEvent.what != MOUSE_UP);
    ClearScreen();
    SelectTileTable(0x3e9);
    Setpalette((short *)gStandardPalette);
    SetCursor(gCursors);
  }
  return;
}


// ===== DivideParty @ 000147e4

/* Leaves the ships chosen in SelectShipsToLeave as a party of its own in
   the first free gOtherParties slot, with 8 men per ship (and the men the
   remaining ships cannot hold), its share of the gold and some food; the
   cargo is shared out in the trade screen.  Returns the party's
   encounterParty number, 0 if cancelled.
   [source: travel.c]
   ---- analysis note:
   Leaves the ships chosen in SelectShipsToLeave as a second party in the first free gOtherParties
   slot: 8 crew
   per ship plus whatever the remaining ships cannot hold, gold split by crew, (crew * 7 >> 8) + 1
   tons of food,
   then TradeScreen(TRADE_PARTY) for goods / cargo2 / cannon / food (repeated with CStr 0xA6 while
   prices[6] < 0).
   Returns encounterParty (slot + 1), 0 if cancelled.
   BUG: gParty.crew -= 8 * ships is unchecked; with too few crew it wraps and the land party gets
   ~65000 men
   while the parties are apart. gParty.foodTons -= party food (byte) is unchecked too. */

short DivideParty(void)

{
  Handle shipList;
  int result;
  ulong i;
  ulong j;
  long k;
  Party *party;
  undefined2 uVar1;
  ushort shipMask;
  ushort amounts [7];
  short prices [7];
  byte n;
  
  ClearScreen();
  for (party = gOtherParties; party->shipCount != 0; party = party + 1) {
  }
  shipMask = SelectShipsToLeave(0);
  if (shipMask == 0) {
    result = 0;
  }
  else {
    ClearScreen();
    party->x = gParty.x;
    party->y = gParty.y;
    party->fleetPoints = 0;
    party->shipCount = 0;
    for (i = 0; i < gParty.shipCount; i = i + 1) {
      for (; ((ulong)shipMask & 1LL << ((uint)i & 0x3f)) != 0; shipMask = shipMask >> 1) {
        n = party->shipCount;
        party->shipCount = party->shipCount + 1;
        party->ships[n] = gParty.ships[i];
        party->fleetPoints = ((byte)gParty.ships[i] & 7) * '\x02' + '\x02' + party->fleetPoints;
        for (j = i; j < gParty.shipCount; j = j + 1) {
          gParty.ships[j] = gParty.ships[j + 1];
        }
        gParty.shipCount = gParty.shipCount - 1;
      }
    }
    gParty.fleetPoints = gParty.fleetPoints - party->fleetPoints;
    party->foodFrac = 0;
    party->foodTons = 0;
    party->cannon = 0;
    party->cargo2Tons = 0;
    party->goodsTons = 0;
    party->crew = (uint)party->shipCount << 3;
                    /* BUG: unchecked sub.w - fewer than 8 crew per departing ship wraps gParty.crew
                       to ~65000 */
    gParty.crew = gParty.crew - party->crew;
    shipList = BuildShipListText(&gParty,0);
    ShowTextWindowHandle(24,120,shipList);
    DisposeHandle(shipList);
    shipList = BuildShipListText(party,0);
    ShowTextWindowHandle(168,120,shipList);
    DisposeHandle(shipList);
    i = 0;
    for (j = 0; j < gParty.shipCount; j = j + 1) {
      i = (long)(int)((gParty.ships[j].type + 2) * 0x20) + i;
    }
    if (i < gParty.crew) {
      party->crew = (gParty.crew - (ushort)i) + party->crew;
      gParty.crew = (ushort)i;
    }
    result = gParty.crew + party->crew;
    uVar1 = 0;
    i = vrmul((ulong)gParty.gold10,(ulong)party->crew);
    i = vrdiv(i,CONCAT22(uVar1,result));
    party->gold10 = (ushort)i;
    gParty.gold10 = gParty.gold10 - party->gold10;
    for (k = 0; k < 7; k = k + 1) {
      prices[k] = 0;
      amounts[k] = 0;
    }
    amounts[0] = party->gold10;
    amounts[1] = party->crew;
    amounts[5] = (party->crew * 7 >> 8) + 1;
    amounts[6] = (uint)party->fleetPoints * 10;
                    /* BUG: unchecked sub.b - too little food wraps gParty.foodTons */
    gParty.foodTons = gParty.foodTons - (char)amounts[5];
    while( true ) {
      TradeScreen(TRADE_PARTY,amounts,prices);
      if (-1 < prices[6]) break;
      ShowCStrWindow(16,64,CSTR_WE_DONT_ENOUGH_ROOM);
      WaitClickToContinue(96,176);
    }
    party->goodsTons = (byte)amounts[2];
    party->cargo2Tons = (byte)amounts[3];
    party->cannon = (byte)(amounts[4] << 1);
    party->foodTons = (byte)amounts[5];
    result = (int)((long)&party[-0x2002].foodFrac / 0x1c) + 1;
    gVoyageState.encounterParty = result;
  }
  return result;
}


// ===== RejoinParty @ 00014aea

/* Takes the party met (gVoyageState.encounterParty) back: crew, gold and
   ships (over 8 ships some must be abandoned), then its cargo in the trade
   screen, throwing overboard what does not fit.  Frees its slot.
   [source: travel.c]
   ---- analysis note:
   Merges gOtherParties[encounterParty - 1] back: crew and gold10, ships (CStr 0xA7 picks ships to
   abandon over 8),
   then TradeScreen(TRADE_LEAVE) for its food / goods / cargo2 / cannon and, if the hold overflows,
   TradeScreen(TRADE_OVERBOARD). Frees the slot, hides its map sprite, encounterParty = 0,
   ComputeMorale.
   Note: '*(Ship *)(lVar3 + 0x3803f + i)' below is gOtherParties[encounterParty - 1].ships[i]; the
   code walks A5 = &gOtherParties[n] and Ghidra folds it into a constant. */

void RejoinParty(void)

{
  long lVar1;
  Handle items;
  short drop;
  int k;
  ulong i;
  Ship aSStackY_8029 [32715];
  Party merged;
  short prices [5];
  ushort amounts [5];
  long slot;
  uint total;
  
  slot = (long)(gVoyageState.encounterParty + -1);
  lVar1 = slot * 0x1c;
  ClearScreen();
  gParty.crew = gOtherParties[slot].crew + gParty.crew;
  gParty.gold10 = gOtherParties[slot].gold10 + gParty.gold10;
  total = (uint)gOtherParties[slot].shipCount + (uint)gParty.shipCount;
  if (total < 9) {
    k = 0;
    for (i = (ulong)gParty.shipCount; (long)i < (long)(int)total; i = i + 1) {
      gParty.ships[i] = *(Ship *)(lVar1 + 0x3803f + (long)k);
      gParty.fleetPoints =
           (*(byte *)(lVar1 + 0x3803f + (long)k) & 7) * '\x02' + '\x02' + gParty.fleetPoints;
      k = k + 1;
    }
    gParty.shipCount = (byte)total;
  }
  else {
    for (i = 0; i < gParty.shipCount; i = i + 1) {
      merged.ships[(int)i] = gParty.ships[i];
    }
    k = 0;
    for (i = (ulong)gParty.shipCount; (long)i < (long)(int)total; i = i + 1) {
                    /* gParty-side copy of party->ships[d6]: A5 = &gOtherParties[encounterParty -
                       1], 0x13(A5,D6) = ships[i]. In the decompile '*(Ship *)(lVar3 + 0x3803f + i)'
                       is gOtherParties[n].ships[i] (0x3803F = gOtherParties[0].ships). */
      merged.ships[(int)i] = *(Ship *)(lVar1 + 0x3803f + (long)k);
      k = k + 1;
    }
    merged.shipCount = (byte)total;
    while (8 < merged.shipCount) {
      items = BuildShipListText(&merged,CSTR_DO_NOT_ENOUGH_LIEUTENANTS);
      drop = ShowMenuHandle(2,16,items);
      DisposeHandle(items);
      merged.shipCount = merged.shipCount - 1;
      for (i = (ulong)drop; i < merged.shipCount; i = i + 1) {
        merged.ships[(int)i] = merged.ships[i + 1];
      }
    }
    gParty.fleetPoints = 0;
    for (lVar1 = 0; lVar1 < 8; lVar1 = lVar1 + 1) {
      gParty.ships[lVar1] = merged.ships[(int)lVar1];
      gParty.fleetPoints = ((byte)gParty.ships[lVar1] & 7) * '\x02' + '\x02' + gParty.fleetPoints;
    }
    gParty.shipCount = 8;
  }
  amounts[0] = 0;
  amounts[1] = (ushort)gOtherParties[slot].foodTons;
  amounts[2] = (ushort)gOtherParties[slot].goodsTons;
  amounts[3] = (ushort)gOtherParties[slot].cargo2Tons;
  amounts[4] = (ushort)(gOtherParties[slot].cannon >> 1);
  for (k = 0; k < 5; k = k + 1) {
    prices[k] = 0;
  }
  ClearScreen();
  TradeScreen(TRADE_LEAVE,amounts,prices);
  if ((int)((uint)gParty.fleetPoints * 10 -
           ((uint)gParty.cargo2Tons +
           (uint)gParty.goodsTons + (uint)gParty.foodTons + (uint)(gParty.cannon >> 1))) < 0) {
    ClearScreen();
    for (lVar1 = 0; lVar1 < 5; lVar1 = lVar1 + 1) {
      prices[lVar1] = 0;
      amounts[lVar1] = 0;
    }
    TradeScreen(TRADE_OVERBOARD,amounts,prices);
  }
  gOtherParties[slot].crew = 0;
  gOtherParties[slot].shipCount = 0;
  gSpriteFrame[(gVoyageState.encounterParty + -1) * -2 + 9] = MSPR_NONE;
  gVoyageState.encounterParty = 0;
  ComputeMorale();
  return;
}


// ===== SelectShipsToLeave @ 00014d88

/* The check list of gParty's ships: clicking row n toggles ship n - 1
   (but one ship must stay); row 0 ends.  Returns the mask (bit i: ship i
   leaves).
   [source: travel.c]
   ---- analysis note:
   Check list CStr 0xA5 + gParty's ships: clicking row n toggles ship n - 1 unless every ship would
   be selected (one stays); row 0 ends. Returns the mask (bit i = ship i stays behind). */

ushort SelectShipsToLeave(ushort mask)

{
  uint bit;
  Rect listRect;
  short row;
  short firstLine;
  Handle text;
  uint newMask;
  byte shipCount;
  
  shipCount = gParty.shipCount & 0x3f;
  text = BuildShipListText(&gParty,CSTR_SELECT_SHIPS_WANT_LEAVE);
  HLock(text);
  gDisabledChoices = 0;
  firstLine = DrawTextWindow(24,8,*text,&listRect,(BitMap *)0x0);
  gThePort->mode = MODE_OPAQUE;
  while (row = TrackCheckListRow(firstLine,&listRect), row != 0) {
    bit = 1 << (row - 1U & 0x3f);
    newMask = bit ^ mask;
    if (newMask == (1 << shipCount) - 1U) {
    }
    else {
      DrawCheckBox(row,firstLine,&listRect,(uint)((newMask & bit) != 0));
      mask = newMask;
    }
  }
  DisposeHandle(text);
  gThePort->mode = MODE_NORMAL;
  return mask;
}


// ===== TrackCheckListRow @ 00014e92

/* Highlights the 8-pixel row under the mouse, from line firstLine of rect
   on (rows disabled in gDisabledChoices excepted), until one is clicked;
   returns it (0-based).
   [source: travel.c]
   ---- analysis note:
   Highlights the 8-pixel row under the mouse from line firstLine of rect
   (RecolorRect 4/9), ignores rows disabled in gDisabledChoices, returns the clicked row (0-based).
    */

short TrackCheckListRow(short firstLine,Rect *rect)

{
  short sVar1;
  ulong row;
  int iVar2;
  ulong prevRow;
  int iVar3;
  int clicked;
  Rect hilite;
  Point mouse;
  int topOfs;
  
  prevRow = 0xffffffff;
  topOfs = firstLine * 8;
  rect->top = topOfs + rect->top;
  FlushEvents();
  hilite.left = rect->left + 4;
  hilite.right = rect->right + -4;
  clicked = -1;
  while (clicked == -1) {
    GetMouse(&mouse);
    sVar1 = PtInRect(mouse,rect);
    if (sVar1 == 0) {
      row = 0xffffffff;
    }
    else {
      row = (long)(mouse.v - (rect->top + 1)) / 8 & 0xffff;
    }
    iVar3 = (int)prevRow;
    iVar2 = (int)row;
    if (iVar2 != iVar3) {
      if ((-1 < iVar3) && ((gDisabledChoices & (long)(1 << (prevRow & 0x3f))) == 0)) {
        iVar3 = rect->top + iVar3 * 8;
        hilite.top = iVar3 + 1;
        hilite.bottom = iVar3 + 8;
        HideCursor();
        RecolorRect(&hilite,4,9);
        ShowCursor();
      }
      if ((-1 < iVar2) && ((gDisabledChoices & (long)(1 << (row & 0x3f))) == 0)) {
        iVar3 = rect->top + iVar2 * 8;
        hilite.top = iVar3 + 1;
        hilite.bottom = iVar3 + 8;
        HideCursor();
        RecolorRect(&hilite,9,4);
        ShowCursor();
      }
    }
    prevRow = row & 0xffff;
    sVar1 = GetNextEventHotkeys(-1,&gEvent);
    if ((((sVar1 != 0) && (gEvent.what == MOUSE_UP)) && (-1 < iVar2)) &&
       ((gDisabledChoices & (long)(1 << (row & 0x3f))) == 0)) {
      HideCursor();
      RecolorRect(&hilite,4,9);
      ShowCursor();
      clicked = iVar2;
    }
  }
  rect->top = rect->top - topOfs;
  return clicked;
}


// ===== DrawCheckBox @ 00015024

/* The check box of row (GLYPH_CHECKED or GLYPH_UNCHECKED) in blue.
   [source: travel.c]
   ---- analysis note:
   Check-box glyph 0xCB (checked) / 0xCA at (rect.left + 4,
   rect.top + (row + firstLine) * 8 + 7), colour 1. */

void DrawCheckBox(short row,short firstLine,Rect *rect,short checked)

{
  byte glyph [2];
  
  if (checked == 0) {
    glyph[0] = 0xca;
  }
  else {
    glyph[0] = 0xcb;
  }
  gThePort->fgColor = COLOR_BLUE;
  MoveTo(rect->left + 4,row * 8 + rect->top + firstLine * 8 + 7);
  DrawText(gThePort,(char *)glyph,1);
  gThePort->fgColor = COLOR_TEXT;
  return;
}


// ===== PlaceCastawayOnIsland @ 0001509c

/* After the last ship is lost: looks around the party for a sea point
   enclosed by land and puts the party there.  (The ternaries lack their
   parentheses, and x uses i instead of j, so x and y come out negative and
   nothing is ever found: bug 1.14. FIX_BUGS leaves it alone: a working search
   only reaches two one-square inlets the ship cannot sail out of. As the party
   is not moved, the new ship starts where the old one sank, which is gParty's
   position, so fix 1.16 is not needed here.)
   [source: travel.c]
   ---- analysis note:
   Named: after losing the last ship: searches near the party for a sea point enclosed by land and
   moves the party there (CStr 0x11e context) */

void PlaceCastawayOnIsland(void)

{
  uint uVar1;
  uint uVar2;
  ushort y;
  ushort x;
  Terrain TVar3;
  int iVar4;
  uint uVar5;
  
  uVar1 = (uint)gParty.x;
  uVar2 = (uint)gParty.y;
  uVar5 = 0;
  do {
    if (0xf < (int)uVar5) {
      return;
    }
    y = (uVar5 + 1) * 2;
    if (uVar2 + (uVar5 & 1) != 0) {
      y = (uVar5 + 1) * -2;
    }
    for (iVar4 = 0; iVar4 < 0x10; iVar4 = iVar4 + 1) {
      x = (iVar4 + 1) * 2;
      if (uVar1 + (uVar5 & 1) != 0) {
        x = (iVar4 + 1) * -2;
      }
      if ((((((5 < (int)x) && ((int)x < 154)) && (5 < (int)y)) &&
           (((int)y < 194 && ((int)(y + x * -2) < 0x41)))) &&
          ((TVar3 = GetTerrain(x,y), TVar3 == TERRAIN_SEA &&
           ((TVar3 = GetTerrain(x,y - 1), TVar3 == TERRAIN_LAND &&
            (TVar3 = GetTerrain(x,y + 1), TVar3 == TERRAIN_LAND)))))) &&
         ((TVar3 = GetTerrain(x + 1,y), TVar3 == TERRAIN_LAND &&
          (TVar3 = GetTerrain(x - 1,y), TVar3 == TERRAIN_LAND)))) {
        gParty.x = (byte)x;
        gParty.y = (byte)y;
        return;
      }
    }
    uVar5 = uVar5 + 1;
  } while( true );
}


// ===== PlacePartyNextToTown @ 000151f8

/* Puts the party on a sea point next to town (above, below, below left or
   below right); returns 1 if there is none.  The callers then set
   gVoyageResume to RESUME_NEW (0) when the party was moved.
   [source: travel.c]
   ---- analysis note:
   Named: puts the party on a sea point next to the town (after imprisonment/escape); returns 1 if
   none found */

short PlacePartyNextToTown(City *town)

{
  uint townX;
  uint townY;
  Terrain terrain;
  ushort seaY;
  ushort seaX;
  short result;
  
  townX = (uint)town->x;
  townY = (uint)town->y;
  seaY = townY - 1;
  terrain = GetTerrain(townX,seaY);
  seaX = townX;
  if (terrain != TERRAIN_SEA) {
    seaY = townY + 1;
    terrain = GetTerrain(townX,seaY);
    if (terrain != TERRAIN_SEA) {
      seaY = townY + 2;
      seaX = townX - 1;
      terrain = GetTerrain(seaX,seaY);
      if (terrain != TERRAIN_SEA) {
        seaX = townX + 1;
        terrain = GetTerrain(seaX,seaY);
        if (terrain != TERRAIN_SEA) {
          return 1;
        }
      }
    }
  }
  gParty.y = (byte)seaY;
  gParty.x = (byte)seaX;
  return 0;
}


// ===== LandBattle @ 000152b4

/* The land battle at gCurrentCity.  Returns 1 for a victory, 0 for a
   defeat (with a message unless the crew is gone).
   [source: landbtl.c]
   ---- analysis note:
   Land assault: panel, sprites (MSpr gLandBattleSprites[6] and 29-34), then LandBattleStep until
   gEngineResult is 2 victory (returns 1) or 3 defeat (returns 0; CStr 317 unless the crew is gone);
   1 / 4 redraw the player / enemy morale (CSt#25[morale / 16]), 5 the terrain (CSt#141). Time at
   sea += frames / 99.
   Game rules, see analysis/game_rules.md */

short LandBattle(LandBattleBlock *battle)

{
  int morale;
  TileEffect index;
  CStListId listId;
  Rect terrainRect;
  Rect enemyMoraleRect;
  Rect playerMoraleRect;
  char text [32];
  short i;
  short result;
  
  result = -1;
  HideCursor();
  gThePort->fgColor = COLOR_BLACK;
  gThePort->bkColor = COLOR_WHITE;
  DrawLandBattlePanel(&battle->musketsXP);
  battle->cityOfs = (int)gCurrentCity + -0x7d1c;
  terrainRect.left = 72;
  playerMoraleRect.left = 72;
  enemyMoraleRect.left = 168;
  playerMoraleRect.right = 167;
  terrainRect.right = 304;
  enemyMoraleRect.right = 304;
  enemyMoraleRect.top = 178;
  playerMoraleRect.top = 178;
  terrainRect.top = 186;
  enemyMoraleRect.bottom = 186;
  playerMoraleRect.bottom = 186;
  terrainRect.bottom = 194;
  Setcolor(COLOR_ENEMY_FLAG,gLandBattleNationColors[(int)(uint)gCurrentCity->nation]);
  SetSpriteClipRect(0,0,319,155);
  ResetSprites();
  gThePort->mode = MODE_OPAQUE;
  for (i = 0; i < 6; i = i + 1) {
    LoadResourceNoPurge(RT_MSPR,gLandBattleSprites[i]);
  }
  for (i = 0x1d; i < 0x23; i = i + 1) {
    LoadResourceNoPurge(RT_MSPR,i);
  }
  InitSeaSparkles(0x12);
switchD_00015436_default:
  if (result != -1) {
    StopSeaSparkles();
    gThePort->mode = MODE_NORMAL;
    ShutdownSprites();
    for (i = 0; i < 6; i = i + 1) {
      ReleaseResourceById(RT_MSPR,gLandBattleSprites[i]);
    }
    for (i = 0x1d; i < 0x23; i = i + 1) {
      ReleaseResourceById(RT_MSPR,i);
    }
    gThePort->fgColor = COLOR_TEXT;
    gThePort->bkColor = COLOR_BACKGROUND;
    ShowCursor();
    return result;
  }
  gMouseKeysEnabled = 0;
  LandBattleStep(battle);
  gMouseKeysEnabled = 1;
  switch(gEngineResult.code) {
  case 1:
    FillRectColor(&playerMoraleRect,gThePort->bkColor);
    MoveTo(72,184);
    morale = battle->panelMoraleSel;
    break;
  case 2:
    result = 1;
    gTownAlert = battle->frames / 99 + gTownAlert;
    ClearScreen();
    goto switchD_00015436_default;
  case 3:
    result = 0;
    gTownAlert = battle->frames / 99 + gTownAlert;
    ClearScreen();
    ShowCursor();
    if (1 < gParty.crew) {
      ShowCStrWindowFormatted
                (24,24,CSTR_MEN_SCATTERED_EXHAUSTED_ATTACK,(int)((ulong)gCurrentCity->name >> 0x10),
                 (int)gCurrentCity->name);
      WaitClickToContinue(88,160);
    }
    HideCursor();
    goto switchD_00015436_default;
  case 4:
    FillRectColor(&enemyMoraleRect,gThePort->bkColor);
    MoveTo(168,184);
    morale = battle->panelMoraleEnemy;
    break;
  case 5:
    FillRectColor(&terrainRect,gThePort->bkColor);
    MoveTo(72,192);
    FormatIndString(text,CSTL_LAND_BATTLE_LABELS,battle->tileEffectSel);
    DrawCString(text);
    MoveTo(168,192);
    index = battle->tileEffectEnemy;
    listId = CSTL_LAND_BATTLE_LABELS;
    goto LAB_00015474;
  default:
    goto switchD_00015436_default;
  }
  index = morale / 0x10;
  listId = CSTL_MORALE;
LAB_00015474:
  FormatIndString(text,listId,index);
  DrawCString(text);
  goto switchD_00015436_default;
}


// ===== DrawLandBattlePanel @ 0001564c

/* The panel (0, 155)-(319, 199): pirate party / defenders, men and
   muskets, morale, terrain.  Stores the x of the two musket numbers.
   [source: landbtl.c]
   ---- analysis note:
   Draws the land-battle panel (0,155)-(319,199) with a window frame and the CSt#141 labels: 'Pirate
   party' (x 72) / 'Defenders' (x 168) at y 168; '   men,    muskets' at x 8 and 168, y 176;
   'Morale:' with CSt#25[4] 'Strong' for both sides at y 184; 'Terrain:' at y 192. Stores the x of
   the musket numbers: musketsX[0] = width of 'men, ' + 8 (player), musketsX[1] = musketsX[0] + 160
   (defenders); LandBattle passes &block->musketsXP.
   Named: bottom panel CSt# 0x8d: Pirate party / Defenders, men/muskets, Terrain:, Morale: (CSt#
   0x19) */

void DrawLandBattlePanel(short *musketsX)

{
  char *pcVar1;
  short menWidth;
  char label [32];
  Rect rect;
  
  rect.left = 0;
  rect.top = 155;
  rect.right = 319;
  rect.bottom = 199;
  FillRectColor(&rect,gThePort->bkColor);
  DrawWindowFrame(&rect,0);
  MoveTo(72,168);
  FormatIndString(label,CSTL_LAND_BATTLE_LABELS,LABEL_PIRATES);
  DrawCString(label);
  MoveTo(168,168);
  FormatIndString(label,CSTL_LAND_BATTLE_LABELS,LABEL_DEFENDERS);
  DrawCString(label);
  FormatIndString(label,CSTL_LAND_BATTLE_LABELS,LABEL_MEN_MUSKETS);
  MoveTo(8,176);
  DrawCString(label);
  MoveTo(168,176);
  DrawCString(label);
  pcVar1 = strchr(label,0x2c);
  menWidth = TextWidth(label,0,((int)pcVar1 - (int)label) + 2);
  *musketsX = menWidth + 8;
  musketsX[1] = *musketsX + 0xa0;
  MoveTo(8,184);
  FormatIndString(label,CSTL_LAND_BATTLE_LABELS,LABEL_MORALE);
  DrawCString(label);
  MoveTo(72,184);
  FormatIndString(label,CSTL_MORALE,MORALE_STRONG);
  DrawCString(label);
  MoveTo(168,184);
  DrawCString(label);
  MoveTo(8,192);
  FormatIndString(label,CSTL_LAND_BATTLE_LABELS,LABEL_TERRAIN);
  DrawCString(label);
  return;
}


// ===== SackTown @ 00015830

/* The sack of gCurrentCity after a victory: the plunder (more when the
   treasure fleet or the silver train is in town), the losses of the town,
   maybe a new governor of the player's choice; then the trade screen.
   [source: landbtl.c]
   ---- analysis note:
   Sack of the town after a won assault: prosperity -20, town marked known, picture Anim 10 + CStr
   319; mission 4 target -> MissionReached. gold hidden (CStr 321, CSt#26 Some / Much / Most) when
   gTownAlert >= 12. loot = {gold10 = town gold1000 * 1500 / (gTownAlert + 15), food / goods /
   cargo2 = rnd(prosperity), cannon = forts * 6}; treasure fleet (CStr 312) / silver train (CStr
   313) in town add FleetGold * 20 and are logged. Town gold -= loot / 50, prosperity -20 again,
   ApplyRepChange(-1) (-2 more and fame +2 when loot >= 100), attitude -3. If gParty.crew >= c +
   rnd(c) (c = citizens100 * 10) the player picks the new governor's nation (CStr 320; attitude 2,
   new daughter, reputation +3 with it) and log 0x16, else log 3. Then TradeScreen(3, loot, prices)
   with all prices 0.
   Game rules, see analysis/game_rules.md */

void SackTown(void)

{
  byte bVar1;
  ulong uVar2;
  int iVar4;
  char *pcVar3;
  ushort uVar5;
  uint garrison;
  NationW nationThenParam;
  LogType type;
  int iVar6;
  ushort defenders;
  ushort loot [5];
  short prices [5];
  char quantity [16];
  short tmp;
  int i;
  
  if (gCurrentCity->prosperity < 0x15) {
    gCurrentCity->prosperity = 0;
  }
  else {
    gCurrentCity->prosperity = gCurrentCity->prosperity - 0x14;
  }
  gCurrentCity->flags = gCurrentCity->flags | CITY_KNOWN;
  PreloadResource(RT_ANIM,ANIM_HAPPY);
  PreloadResource(RT_CSTR,CSTR_ONCE_PROUD_TOWN_MERCY);
  PreloadResource(RT_CSTR,CSTR_TOWN_HAD_WARNING_PARTYS);
  uVar2 = XbiosRandom();
  SelectSound(TUNE_GROUP_GOOD_NEWS,(uint)uVar2 & 7);
  DrawPicture(88,80,ANIM_HAPPY);
  ShowCStrWindowFormatted
            (16,8,CSTR_ONCE_PROUD_TOWN_MERCY,(int)((ulong)gCurrentCity->name >> 0x10),
             (int)gCurrentCity->name);
  PlaySelectedSound(TUNE_GROUP_KEEP,-1);
  WaitClickToContinue(80,160);
  if ((gMission.type == MISSION_RESCUE_SON) && ((int)(char)gMission.targetTown == gCurrentCityIndex)
     ) {
    MissionReached();
  }
  if (0xb < gTownAlert) {
    if ((gTownAlert + -0xc) / 0xf < 2) {
      iVar4 = (gTownAlert + -0xc) / 0xf;
    }
    else {
      iVar4 = 2;
    }
    if (-1 < iVar4) {
      pcVar3 = FormatIndString(quantity,CSTL_QUANTITY,iVar4);
      ShowCStrWindowFormatted
                (16,32,CSTR_TOWN_HAD_WARNING_PARTYS,(int)((ulong)pcVar3 >> 0x10),(int)pcVar3);
      WaitClickToContinue(80,160);
    }
  }
  CheckEvilSpaniardInTown();
  for (i = 1; i < 5; i = i + 1) {
    if (gCurrentCity->prosperity == 0) {
      uVar5 = 0;
    }
    else {
      bVar1 = gCurrentCity->prosperity;
      uVar2 = XbiosRandom();
      uVar5 = (ushort)((uVar2 & 0xffff) % (ulong)bVar1);
    }
    loot[i] = uVar5;
    prices[i] = 0;
  }
  iVar4 = gTownAlert + 0xf;
  iVar6 = iVar4 >> 0xf;
  uVar2 = vrmul((ulong)gCurrentCity->gold1000,0x5dc);
  uVar2 = vrdiv(uVar2,CONCAT22(iVar6,iVar4));
  loot[0] = (ushort)uVar2;
  prices[0] = 0;
  if (gCurrentCityIndex == gTreasureFleetTown) {
    gTreasureFleetTown = 0xff;
    AddLogEntry(LOG_FLEET_CAPTURED,0);
    gWrapWidth = 144;
    ShowCStrWindow(40,80,CSTR_CAPTURED_ROYAL_SPANISH_TREASURE);
    WaitClickToContinue(80,160);
    loot[0] = (uint)gMainTables.treasureGalleon.gold * 0x14 + loot[0];
    gTreasureFleetRoutePos = 0x10;
  }
  if (gCurrentCityIndex == gSilverTrainTown) {
    gSilverTrainTown = 0xff;
    AddLogEntry(LOG_TRAIN_CAPTURED,0);
    gWrapWidth = 240;
    ShowCStrWindow(32,80,CSTR_CAPTURED_SILVER_TRAIN_BEARING);
    WaitClickToContinue(80,160);
    loot[0] = (uint)gMainTables.treasureGalleon.gold * 0x14 + loot[0];
    gSilverTrainRoutePos = 0x10;
  }
  if ((uint)gCurrentCity->gold1000 < loot[0] / 0x32) {
    gCurrentCity->gold1000 = 0;
  }
  else {
    gCurrentCity->gold1000 = gCurrentCity->gold1000 - (char)(loot[0] / 0x32);
  }
  if (gCurrentCity->prosperity < 0x14) {
    gCurrentCity->prosperity = 0;
  }
  else {
    gCurrentCity->prosperity = gCurrentCity->prosperity - 0x14;
  }
  ApplyRepChange(-1);
  if (99 < loot[0]) {
    ApplyRepChange(-2);
    gFame = gFame + 2;
  }
  gCurrentCity->attitude = gCurrentCity->attitude + -3;
  garrison = (uint)gCurrentCity->citizens100 * 10;
  if (garrison == 0) {
    iVar4 = 0;
  }
  else {
    uVar2 = XbiosRandom();
    iVar4 = (int)((uVar2 & 0xffff) % (ulong)garrison);
  }
  if (gParty.crew < iVar4 + garrison) {
    type = LOG_PLUNDERED;
    nationThenParam = gCurrentCityIndex;
  }
  else {
    nationThenParam = ShowCStrMenu(24,24,CSTR_LOCAL_GOVERNOR_FLEES_SIGHT);
    gCurrentCity->nation = (Nation8)nationThenParam;
    gCurrentCity->attitude = 2;
    uVar2 = XbiosRandom();
    gCurrentCity->daughter = (DaughterFlags8)uVar2 & 0xf;
    if (nationThenParam != gCityNation) {
      gReputation[(int)nationThenParam] = gReputation[(int)nationThenParam] + '\x03';
      ApplyRepChange(-2);
      gCityNation = nationThenParam;
    }
    type = LOG_TOWN_CAPTURED;
    nationThenParam = nationThenParam | gCurrentCityIndex << 2;
  }
  AddLogEntry(type,nationThenParam);
  loot[4] = (uint)gCurrentCity->forts * 6;
  TradeScreen(TRADE_PLUNDER,loot,prices);
  StopCurrentSound();
  return;
}


// ===== LandBattleStep @ 00015cc8

/* Runs frames of the battle (one per 15 VBLs) until an event is set:
   the census every 16 frames (no defenders: victory; fewer than 2 men or
   1000 frames without a shot: defeat), the fire button cycling the
   selected unit, then for each unit its movement (steered, or towards its
   target), terrain and sprite, its shot at the nearest enemy within 128
   and, for the defenders, the choice to attack, hold or fall back.  At the
   end the survivors go back to gParty and the town.
   [source: landbtl.c]
   ---- analysis note:
   Runs land-battle frames (VBL + 15 each) until block->event is set: every 16 frames totals (no
   defenders -> 2 victory, player men < 2 or 1000 frames without a shot -> 3 defeat; every 64 frames
   aggressive = defenders outweigh half the visible player units); fire cycles the selected unit;
   each unit moves by joystick (selected unit) or towards its target, gets terrain / visibility,
   fires at the nearest enemy within 128 (damage halved in cover, doubled in water, /4 against the
   garrison), and the AI picks attack / hold / fall back to the garrison. On 2 / 3 writes
   gParty.crew and town soldiers10 back.
   Game rules, see analysis/game_rules.md */

void LandBattleStep(LandBattleBlock *battle)

{
  short *psVar1;
  LandUnitFlags *pLVar2;
  LandUnitFlags LVar3;
  undefined3 extraout_var;
  undefined3 extraout_var_00;
  char cVar9;
  Point input;
  short sVar6;
  int iVar7;
  long lVar4;
  SoundId SVar8;
  ulong uVar5;
  undefined4 unaff_D3;
  uint unitIdx;
  uint uVar10;
  MSprId8 MVar13;
  int iVar11;
  ushort uVar12;
  undefined2 uVar14;
  undefined2 uVar15;
  byte savedSpriteAttr [8];
  ulong nextVbl;
  void *unitPtr;
  Point steer;
  ushort lastEnemy;
  uint enemyEnd;
  void *slot;
  long startVbl;
  
  do {
    startVbl = gVblCount;
    battle->event = 0;
    battle->queuedSound = SND_NONE;
    if (battle->frames == 0) {
      LandBattleInitSelection(battle);
    }
    if ((battle->frames & 0xfU) == 0) {
      battle->playerMen_firepower = 0;
      battle->enemies_y = 0;
      battle->visPlayers_x = 0;
      for (unitIdx = 1; (int)unitIdx < 8; unitIdx = unitIdx + 1) {
        BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(int)(unitIdx << 4)),
                  &battle->unit,0x10);
        if (0 < (int)(battle->unit).flags) {
          if ((unitIdx & 4) == 0) {
            battle->playerMen_firepower = (battle->unit).men + battle->playerMen_firepower;
            if (((battle->unit).flags & LU_VISIBLE) != LU_NONE) {
              battle->visPlayers_x = battle->visPlayers_x + 54;
            }
          }
          else {
            battle->enemies_y = battle->enemies_y + 54;
          }
        }
      }
      if (battle->enemies_y == 0) {
        battle->event = EVENT_VICTORY;
      }
      if (battle->playerMen_firepower < 2) {
        battle->event = EVENT_DEFEAT;
      }
      if (((battle->frames & 0x3fU) == 0) &&
         (battle->aggressive = (uint)(battle->visPlayers_x / 2 < battle->enemies_y),
         999 < battle->framesSinceShot)) {
        battle->event = EVENT_DEFEAT;
      }
    }
    battle->frames = battle->frames + 1;
    battle->framesSinceShot = battle->framesSinceShot + 1;
    GetSteeringInput(STEER_MODE_ZONE,(short)((ulong)unaff_D3 >> 0x10));
    cVar9 = IsFireButton();
    battle->fireButton_approachDy = (short)CONCAT31(extraout_var,cVar9);
    if ((battle->fireLatch == 0) && (0 < battle->fireButton_approachDy)) {
      for (iVar11 = 7; 0 < iVar11; iVar11 = iVar11 + -1) {
        unitIdx = battle->selectedUnit_crewLeft + 1U & 3;
        if (unitIdx == 0) {
          unitIdx = 1;
        }
        battle->selectedUnit_crewLeft = unitIdx;
        BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(int)(unitIdx << 4)),
                  &battle->unit,0x10);
        if ((battle->unit).flags != LU_NONE) break;
      }
      battle->event = EVENT_PLAYER_MORALE;
      battle->fireLatch = 1;
    }
    if (0 < battle->fireLatch) {
      battle->fireLatch = battle->fireButton_approachDy;
    }
    battle->explosion_approachDx = 0;
    for (unitIdx = 1; (int)unitIdx < 8; unitIdx = unitIdx + 1) {
      slot = (void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(int)(unitIdx << 4));
      BlockMove(slot,&battle->unit,0x10);
      if ((battle->unit).flags == LU_NONE) {
        gSpriteY[(int)unitIdx] = 0;
      }
      else {
        battle->tileEffect_defendersLeft =
             (int)(char)gMainTables.tileEffect
                        [(int)((int)(char)gScreenTiles[(battle->unit).y >> 5][(battle->unit).x >> 5]
                              & 0xf)];
        if (battle->tileEffect_defendersLeft != 1) {
          pLVar2 = &(battle->unit).flags;
          *pLVar2 = *pLVar2 | LU_VISIBLE;
        }
        uVar10 = battle->tileEffect_defendersLeft + 1;
        if ((unitIdx & 4) != 0) {
          uVar10 = uVar10 & 3;
        }
        battle->speed_fortsLeft = (int)(9 / (long)(int)(uVar10 + 2)) << 1;
        if (battle->tileEffect_defendersLeft == 0) {
          battle->speed_fortsLeft = ((battle->unit).flags & LU_CAVALRY) + battle->speed_fortsLeft;
        }
        if (0x10 < (battle->unit).morale) {
          battle->speed_fortsLeft = battle->speed_fortsLeft / 2 + battle->speed_fortsLeft;
        }
        battle->moved = 0;
        if ((int)(unitIdx & 4) <
            (int)((battle->fireButton_approachDy + (uint)(battle->selectedUnit_crewLeft == unitIdx))
                 - (battle->unit).targetX)) {
          input = GetSteeringInput(STEER_MODE_ZONE,(short)((ulong)unaff_D3 >> 0x10));
          steer.h = input.h;
          if ((long)input < 0) {
            iVar11 = -steer.h;
          }
          else {
            iVar11 = steer.h;
          }
          battle->moved = iVar11;
          (battle->unit).x = (battle->speed_fortsLeft * steer.h) / 2 + (battle->unit).x;
          steer.v = input.v;
          if (steer.v < 0) {
            iVar11 = -steer.v;
          }
          else {
            iVar11 = steer.v;
          }
          battle->moved = iVar11 + battle->moved;
          psVar1 = &(battle->unit).y;
          *psVar1 = (battle->speed_fortsLeft * steer.v) / 2 + *psVar1;
          gSpriteAttr[(int)unitIdx] = gSpriteAttr[(int)unitIdx] | 0x10;
LAB_000160f6:
          if (((battle->unit).x < 0) ||
             (((0x4ff < (battle->unit).x || ((battle->unit).y < 0)) || (0x25f < (battle->unit).y))))
          {
            (battle->unit).flags = LU_NONE;
          }
          else {
            cVar9 = IsFireButton();
            if ((int)CONCAT31(extraout_var_00,cVar9) == 0) {
              battle->fireLatch = 0;
            }
            iVar11 = (unitIdx & 4 ^ 4) + ((battle->unit).flags & LU_VISIBLE);
            if ((battle->unit).flags == LU_FORT) {
              iVar11 = iVar11 + 1;
              pLVar2 = &(battle->unit).flags;
              *pLVar2 = *pLVar2 | LU_VISIBLE;
            }
            if (iVar11 == 0) {
              gSpriteX[(int)unitIdx] = 0;
            }
            else {
              gSpriteX[(int)unitIdx] = ((battle->unit).x >> 2) + 0xe;
              gSpriteY[(int)unitIdx] = ((battle->unit).y >> 2) + 0x28;
              MVar13 = MSPR_MEN26;
              uVar10 = battle->moved + (unitIdx & 4);
              if (uVar10 != 0 &&
                  SCARRY2(battle->moved,unitIdx & 4) == (long)((ulong)uVar10 << 0x10) < 0) {
                MVar13 = ((byte)battle->frames & 1) + MSPR_MEN26;
              }
              if ((int)unitIdx < 4) {
                MVar13 = MVar13 + MSPR_PERSON;
              }
              if (((battle->unit).flags & LU_CAVALRY) != LU_NONE) {
                MVar13 = MVar13 + MSPR_BARQ07;
              }
              if ((battle->tileEffect_defendersLeft == 3) && ((unitIdx & 4) != 0)) {
                MVar13 = MSPR_BOAT;
              }
              if ((unitIdx & 4) == 0) {
                if (battle->selectedUnit_crewLeft == unitIdx) {
                  gSpriteAttr[(int)unitIdx] = gSpriteAttr[(int)unitIdx] | ATTR_FRAME;
                }
              }
              else if (((battle->unit).flags & LU_TYPE_MASK) == LU_FORT) {
                MVar13 = MSPR_FORT;
              }
              gSpriteFrame[(int)unitIdx] = MVar13;
            }
            if ((battle->frames & 0x1fU) == unitIdx) {
              pLVar2 = &(battle->unit).flags;
              *pLVar2 = *pLVar2 & 0x7f;
              uVar10 = (battle->unit).morale;
              psVar1 = &(battle->unit).morale;
              *psVar1 = *psVar1 + 3;
              if (0x4f < (battle->unit).morale) {
                (battle->unit).morale = 0x4f;
              }
              if ((((battle->unit).morale & 0xfU) != (uVar10 & 0xf)) &&
                 (unitIdx == battle->selectedUnit_crewLeft)) {
                battle->event = EVENT_PLAYER_MORALE;
              }
            }
            BlockMove(&battle->unit,slot,0x10);
            if (unitIdx * 2 != (battle->frames & 0xfU)) goto LAB_00015e94;
            battle->visPlayers_x = (battle->unit).x;
            battle->enemies_y = (battle->unit).y;
            uVar14 = 0;
            uVar15 = 0x50;
            lVar4 = lrmul((long)(battle->unit).men,(long)(battle->unit).morale);
            lVar4 = lrdiv(lVar4,CONCAT22(uVar14,uVar15));
            iVar11 = (int)lVar4;
            if (((battle->unit).flags & LU_TYPE_MASK) == LU_CAVALRY) {
              iVar11 = iVar11 << 2;
            }
            battle->strength = iVar11;
            lVar4 = lrmul((long)iVar11,(long)(battle->unit).muskets);
            battle->playerMen_firepower = (short)(lVar4 >> 4);
            battle->nearestDist = 9999;
            battle->nearestUnit = 0;
            if ((unitIdx & 4) == 0) {
              uVar10 = 4;
            }
            else {
              uVar10 = 1;
            }
            enemyEnd = uVar10 | 3;
            for (; (int)uVar10 <= (int)enemyEnd; uVar10 = uVar10 + 1) {
              BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(int)(uVar10 << 4)),
                        &battle->unit,0x10);
              if (0 < (int)(battle->unit).flags) {
                if ((battle->unit).x < battle->visPlayers_x) {
                  iVar11 = -((battle->unit).x - battle->visPlayers_x);
                }
                else {
                  iVar11 = (battle->unit).x - battle->visPlayers_x;
                }
                battle->scratch = iVar11;
                if ((battle->unit).y < battle->enemies_y) {
                  iVar11 = -((battle->unit).y - battle->enemies_y);
                }
                else {
                  iVar11 = (battle->unit).y - battle->enemies_y;
                }
                if (battle->scratch < iVar11) {
                  iVar11 = iVar11 + battle->scratch / 2;
                }
                else {
                  iVar11 = battle->scratch + iVar11 / 2;
                }
                battle->scratch = iVar11;
                if ((((battle->unit).flags & LU_VISIBLE) == LU_NONE) && (0x1f < battle->scratch)) {
                  battle->scratch = 9999;
                }
                if (battle->scratch < battle->nearestDist) {
                  battle->nearestDist = battle->scratch;
                  battle->nearestUnit = uVar10;
                }
              }
            }
            if ((unitIdx == battle->selectedUnit_crewLeft) && (0 < battle->nearestUnit)) {
              battle->targetUnit = battle->nearestUnit;
            }
            BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x +
                              (long)(battle->nearestUnit << 4)),&battle->unit,0x10);
            if ((battle->nearestDist < 0x80) &&
               ((long)(battle->nearestDist >> 5) * (long)battle->moved == 0)) {
              battle->moved = -1;
              battle->framesSinceShot = 0;
              gSpriteX[0] = ((battle->unit).x >> 2) + 0xe;
              gSpriteY[0] = ((battle->unit).y >> 2) + 0x28;
              battle->explosion_approachDx = 1;
              gEngineResult.code = (unitIdx & 4) == 0;
              battle->scratch = (uint)gEngineResult.code;
              if ((bool)gEngineResult.code) {
                SVar8 = SND_VOLLEY_PIRATES;
              }
              else {
                SVar8 = SND_VOLLEY_DEFENDERS;
              }
              battle->queuedSound = SVar8;
              PlaySound(battle->queuedSound);
              battle->tileEffect_defendersLeft =
                   (int)(char)gMainTables.tileEffect
                              [(int)((int)(char)gScreenTiles[(battle->unit).y >> 5]
                                                [(battle->unit).x >> 5] & 0xf)];
              if (battle->nearestDist < 0x20) {
                battle->nearestDist = 0x1f;
                battle->playerMen_firepower = battle->strength;
              }
              iVar11 = battle->playerMen_firepower << 5;
              if (battle->tileEffect_defendersLeft == 1) {
                iVar11 = iVar11 >> 1;
              }
              if (battle->tileEffect_defendersLeft == 3) {
                iVar11 = iVar11 << 1;
              }
              if ((((battle->unit).flags & LU_TYPE_MASK) == LU_FORT) &&
                 (iVar11 = iVar11 >> 2, battle->nearestDist < 0x20)) {
                battle->event = EVENT_VICTORY;
              }
              if ((battle->nearestDist == 0) ||
                 ((long)(iVar11 + 0x10) / (long)battle->nearestDist == 0)) {
                sVar6 = 0;
              }
              else {
                iVar7 = battle->nearestDist;
                uVar5 = XbiosRandom();
                sVar6 = (short)((uVar5 & 0xffff) % ((long)(iVar11 + 0x10) / (long)iVar7 & 0xffffU));
              }
              battle->scratch = sVar6;
              iVar11 = (battle->unit).men - ((battle->scratch >> 1) + 1);
              if (iVar11 < 0) {
                iVar11 = 0;
              }
              if (999 < iVar11) {
                iVar11 = 999;
              }
              (battle->unit).men = iVar11;
              if ((battle->unit).men == 0) {
                iVar11 = 0;
              }
              else {
                iVar11 = (battle->unit).morale - (battle->scratch << 7) / (battle->unit).men;
              }
              if (iVar11 < 0) {
                iVar11 = 0;
              }
              if (0xff < iVar11) {
                iVar11 = 0xff;
              }
              (battle->unit).morale = iVar11;
              if (iVar11 == 0) {
                psVar1 = &(battle->unit).men;
                *psVar1 = *psVar1 - ((battle->unit).men >> 3);
              }
              if (battle->nearestUnit == battle->selectedUnit_crewLeft) {
                battle->event = EVENT_PLAYER_MORALE;
              }
              if (((battle->unit).men == 0) && (((battle->unit).flags & LU_TYPE_MASK) != LU_FORT)) {
                (battle->unit).flags = LU_NONE;
              }
              BlockMove(&battle->unit,
                        (void *)((long)&gMoveHistory_gLandUnits[0].x +
                                (long)(battle->nearestUnit << 4)),0x10);
            }
            battle->visPlayers_x = (battle->unit).x;
            battle->enemies_y = (battle->unit).y;
            battle->strength = (battle->unit).men;
            battle->playerMen_firepower = (battle->unit).men * (battle->unit).muskets >> 4;
            battle->tileEffect_defendersLeft =
                 (int)(char)gMainTables.tileEffect
                            [(int)((int)(char)gScreenTiles[(battle->unit).y >> 5]
                                              [(battle->unit).x >> 5] & 0xf)];
            BlockMove(slot,&battle->unit,0x10);
            if (((unitIdx & 4) != 0) && ((battle->unit).targetX = 0, 0 < battle->nearestUnit)) {
              if (((battle->unit).flags & LU_TYPE_MASK) == LU_FORT) {
                battle->garrisonX = (battle->unit).x;
                battle->garrisonY = (battle->unit).y;
                battle->garrisonUnit = unitIdx;
              }
              else {
                battle->scratch = (((battle->unit).flags & LU_CAVALRY) != LU_NONE) + 1;
                iVar11 = (battle->unit).men;
                if (((battle->unit).flags & LU_TYPE_MASK) == LU_CAVALRY) {
                  iVar11 = iVar11 << 1;
                }
                if (battle->strength * 2 < iVar11) {
                  battle->scratch = -1;
                }
                if (((battle->unit).flags & LU_TYPE_MASK) != LU_CAVALRY) {
                  iVar11 = (((battle->unit).men * (battle->unit).muskets >> 4) *
                           (battle->unit).morale) / 0x41;
                  if (battle->tileEffect_defendersLeft == 1) {
                    iVar11 = iVar11 >> 1;
                  }
                  battle->scratch2 = iVar11;
                  if (iVar11 < battle->playerMen_firepower) {
                    battle->scratch = 2;
                  }
                }
                if (battle->aggressive == 0) {
                  battle->scratch = 99;
                }
                if (battle->scratch < battle->nearestDist >> 6) {
                  (battle->unit).targetX = battle->visPlayers_x;
                  (battle->unit).targetY = battle->enemies_y;
                }
                else if (battle->nearestDist >> 6 == battle->scratch) {
                  (battle->unit).targetX = 0;
                }
                else {
                  (battle->unit).targetX = battle->garrisonX;
                  (battle->unit).targetY = battle->garrisonY;
                  (battle->unit).flags = battle->garrisonUnit * 0x10 + ((battle->unit).flags & 0x8f)
                  ;
                }
              }
            }
            if ((((battle->unit).morale < 0x10) && (battle->nearestDist < 100)) &&
               (((battle->unit).flags & LU_TYPE_MASK) != LU_FORT)) {
              (battle->unit).targetX = ((battle->unit).x + (battle->unit).x) - battle->visPlayers_x;
              (battle->unit).targetY = ((battle->unit).y + (battle->unit).y) - battle->enemies_y;
              pLVar2 = &(battle->unit).flags;
              *pLVar2 = *pLVar2 & LU_TYPE_MASK;
            }
            if (battle->moved < 0) {
              pLVar2 = &(battle->unit).flags;
              *pLVar2 = *pLVar2 | LU_VISIBLE;
            }
          }
        }
        else {
          if ((battle->unit).targetX < 1) goto LAB_000160f6;
          sVar6 = Atan2((battle->unit).targetX - (battle->unit).x,
                        (battle->unit).targetY - (battle->unit).y);
          battle->scratch = sVar6 / 2 + (unitIdx & 1) * -0x10 + 8;
          sVar6 = SinMulThunk(battle->scratch,battle->speed_fortsLeft);
          (battle->unit).x = sVar6 / 2 + (battle->unit).x;
          sVar6 = CosMul(battle->scratch,battle->speed_fortsLeft);
          psVar1 = &(battle->unit).y;
          *psVar1 = sVar6 / 2 + *psVar1;
          if ((battle->unit).targetX < (battle->unit).x) {
            iVar11 = -((battle->unit).targetX - (battle->unit).x);
          }
          else {
            iVar11 = (battle->unit).targetX - (battle->unit).x;
          }
          if ((battle->unit).targetY < (battle->unit).y) {
            iVar7 = -((battle->unit).targetY - (battle->unit).y);
          }
          else {
            iVar7 = (battle->unit).targetY - (battle->unit).y;
          }
          if ((0xf < iVar11 + iVar7) ||
             ((battle->unit).targetX = 0, ((battle->unit).flags & LU_MERGE_MASK) == LU_NONE))
          goto LAB_000160f6;
          iVar11 = (battle->unit).men;
          LVar3 = (battle->unit).flags & LU_MERGE_MASK;
          (battle->unit).men = 0;
          (battle->unit).flags = LU_NONE;
          BlockMove(&battle->unit,slot,0x10);
          BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(int)LVar3),&battle->unit,
                    0x10);
          psVar1 = &(battle->unit).men;
          *psVar1 = iVar11 + *psVar1;
          slot = (void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(int)LVar3);
        }
        BlockMove(&battle->unit,slot,0x10);
      }
LAB_00015e94:
    }
    if (0 < battle->explosion_approachDx) {
      BlockMove(gSpriteAttr,savedSpriteAttr,8);
      for (iVar11 = 0; iVar11 < 4; iVar11 = iVar11 + 1) {
        gSpriteFrame[0] = (char)iVar11 + MSPR_EXPLODE0;
        AnimateSprites();
        BlockMove(savedSpriteAttr,gSpriteAttr,8);
      }
    }
    gSpriteX[0] = 0;
    UpdateLandBattlePanel(battle);
    AnimateSprites();
    do {
      uVar5 = gVblCount;
    } while (uVar5 < startVbl + 0xfU);
    if (battle->event != 0) {
      if (1 < (int)battle->event) {
        uVar12 = 0;
        for (iVar11 = 1; iVar11 < 4; iVar11 = iVar11 + 1) {
          BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(iVar11 << 4)),
                    &battle->unit,0x10);
          uVar12 = (battle->unit).men + uVar12;
        }
        if ((int)uVar12 < 1) {
          uVar12 = 1;
        }
        iVar11 = 0;
        gParty.crew = uVar12;
        for (iVar7 = 4; iVar7 < 8; iVar7 = iVar7 + 1) {
          BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(iVar7 << 4)),&battle->unit
                    ,0x10);
          iVar11 = (battle->unit).men + iVar11;
        }
        gCurrentCity->soldiers10 = (byte)((long)iVar11 / 10);
      }
      gEngineResult.code = (byte)battle->event;
      return;
    }
  } while( true );
}


// ===== UpdateLandBattlePanel @ 000168ea

/* The panel, every frame: men and muskets of the selected unit and of
   targetUnit, their morale and terrain (events 4 and 5 when they change).
   [source: landbtl.c]
   ---- analysis note:
   Every frame: draws men and muskets (men * muskets / 16) of the selected player unit (x 8 /
   musketsXP, y 176) and of targetUnit (x 168 / musketsXE); keeps panelMoraleSel / panelMoraleEnemy
   and tileEffectSel / tileEffectEnemy up to date. Sets event 4 when the enemy morale changes its
   /16 step and event 5 when the tile char under either unit changes (lastTileSel_mode /
   lastTileEnemy). +0x06 holds the tile char here.
   Named: draws men/musket counts of the two selected units and looks up their terrain effect
   (gTileEffect) */

void UpdateLandBattlePanel(LandBattleBlock *battle)

{
  BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x +
                    (long)(battle->selectedUnit_crewLeft << 4)),&battle->unit,0x10);
  MoveTo(8,176);
  DrawNumberPadded((battle->unit).men,3);
  MoveTo(battle->musketsXP,176);
  DrawNumberPadded((battle->unit).muskets * (battle->unit).men >> 4,3);
  battle->tileEffect_defendersLeft =
       (int)(char)gScreenTiles[(battle->unit).y >> 5][(battle->unit).x >> 5];
  battle->tileEffectSel =
       (int)(char)gMainTables.tileEffect[(int)(battle->tileEffect_defendersLeft & 0xf)];
  if (battle->tileEffect_defendersLeft != battle->lastTileSel_mode) {
    battle->event = EVENT_TERRAIN;
    battle->lastTileSel_mode = battle->tileEffect_defendersLeft;
  }
  battle->panelMoraleSel = (battle->unit).morale;
  BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(battle->targetUnit << 4)),
            &battle->unit,0x10);
  MoveTo(168,176);
  DrawNumberPadded((battle->unit).men,3);
  MoveTo(battle->musketsXE,176);
  DrawNumberPadded((battle->unit).muskets * (battle->unit).men >> 4,3);
  if (battle->panelMoraleEnemy >> 4 != (battle->unit).morale >> 4) {
    battle->event = EVENT_ENEMY_MORALE;
  }
  battle->panelMoraleEnemy = (battle->unit).morale;
  battle->tileEffect_defendersLeft =
       (int)(char)gScreenTiles[(battle->unit).y >> 5][(battle->unit).x >> 5];
  battle->tileEffectEnemy =
       (int)(char)gMainTables.tileEffect[(int)(battle->tileEffect_defendersLeft & 0xf)];
  if (battle->tileEffect_defendersLeft != battle->lastTileEnemy) {
    battle->event = EVENT_TERRAIN;
    battle->lastTileEnemy = battle->tileEffect_defendersLeft;
  }
  return;
}


// ===== LandBattleInitSelection @ 00016aa0

/* The first frame: player unit 1 and enemy unit 4 selected, the garrison at unit 4.
   [source: landbtl.c]
   ---- analysis note:
   First frame of LandBattleStep: selects player unit 1 and enemy unit 4 (targetUnit), and takes
   unit 4's position (gLandUnits[4], 0x3E56A) as garrisonX / garrisonY.
   Named: first step: selects unit 1 and enemy unit 4 and copies their records */

void LandBattleInitSelection(LandBattleBlock *battle)

{
  battle->selectedUnit_crewLeft = 1;
  battle->targetUnit = 4;
  BlockMove(gMoveHistory_gLandUnits + 4,&battle->unit,0x10);
  battle->garrisonX = (battle->unit).x;
  battle->garrisonY = (battle->unit).y;
  return;
}


// ===== Retire @ 00016ae0

/* The end of the career.  Returns RETIRE_PLAY_ON to go on sailing,
   RETIRE_NEW_GAME for a new game, RETIRE_QUIT to quit.
   [source: retire.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

long Retire(void)

{
  ulong uVar1;
  uint extraout_D0u;
  int i;
  short sVar3;
  YesNo record;
  YesNo playAgain;
  long lVar2;
  double dVar4;
  MWCDouble *right;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined2 uVar13;
  undefined2 uVar14;
  double happiness;
  short job;
  short points;
  short years;
  short ranks;
  
  ranks = 0;
  ClearScreen();
  ShowCStrWindowFormatted(40,56,CSTR_FURTHER_ADVENTURES,3,0xe4fa);
  WaitClickToContinue(96,176);
  if ((gGameFlags & GF_FAMOUS_EXPEDITION) != GF_NONE) {
    ExpeditionReport();
  }
  for (i = 0; i < 4; i = i + 1) {
    ranks = (uint)gRank[i] + ranks;
  }
  uVar5 = 3;
  uVar6 = 0x1c9c;
  dVar4 = ducvt((uint)gLostRelative);
  dVar4 = dldiv(dVar4,(double *)CONCAT22(uVar5,uVar6));
  uVar11 = (undefined2)((ulonglong)dVar4 >> 0x30);
  uVar12 = (undefined2)((ulonglong)dVar4 >> 0x20);
  uVar13 = (undefined2)((ulonglong)dVar4 >> 0x10);
  uVar14 = SUB82(dVar4,0);
  uVar5 = 3;
  uVar6 = 0x1cac;
  dVar4 = ducvt((uint)gWounds);
  dVar4 = dldiv(dVar4,(double *)CONCAT22(uVar5,uVar6));
  uVar7 = (undefined2)((ulonglong)dVar4 >> 0x30);
  uVar8 = (undefined2)((ulonglong)dVar4 >> 0x20);
  uVar9 = (undefined2)((ulonglong)dVar4 >> 0x10);
  uVar10 = SUB82(dVar4,0);
  uVar5 = 3;
  uVar6 = 0x1ca4;
  right = &dv_8;
  dVar4 = ducvt((uint)gMarried);
  dVar4 = dldiv(dVar4,(double *)right);
  dVar4 = dladd(dVar4,(double *)CONCAT22(uVar5,uVar6));
  dVar4 = drsub(dVar4,(double)CONCAT62(CONCAT42(CONCAT22(uVar7,uVar8),uVar9),uVar10));
  happiness = dradd(dVar4,(double)CONCAT62(CONCAT42(CONCAT22(uVar11,uVar12),uVar13),uVar14));
  years = gYearsInEra - (uint)gYearsElapsed;
  uVar5 = 3;
  uVar6 = 0x1cb4;
  dVar4 = dicvt(0x19 - years);
  dVar4 = dldiv(dVar4,(double *)CONCAT22(uVar5,uVar6));
  ddrmul(&happiness,dVar4);
  i = ilcmp(happiness,(double *)&dv_m1_2);
  if (i < 0) {
    happiness = -512.0;
  }
  if ((gGameFlags & GF_FAMOUS_EXPEDITION) == GF_NONE) {
    RetirementReport(ranks,years,happiness);
  }
  else {
    happiness = 131072.0;
  }
  points = PiratePointsAndJob(ranks,years,&job);
  if (((gGameFlags & GF_FAMOUS_EXPEDITION) == GF_NONE) && (gCareerEndInPort != 0)) {
    if ((gDifficulty != DIFFICULTY_DUELIST) &&
       ((uint)((int)((uint)gWounds + years) / (int)((gSpecialSkill == SKILL_MEDICINE) + 3)) < 4)) {
      ClearScreen();
      sVar3 = ShowCStrMenu(24,24,CSTR_LURE_SEA_STRONG_MAY);
      if (sVar3 == LURE_RETURN) {
        gGameFlags = gGameFlags | GF_CONTINUE_CAREER;
        StopCurrentSound();
        return (ulong)extraout_D0u << 0x10;
      }
    }
    if ((-1 < points) &&
       (record = ShowCStrMenu(32,88,CSTR_DO_WISH_EXPLOITS_RECORDED), record == MENU_YES)) {
      HallOfFame(job,points);
    }
  }
  gCareerEndInPort = 1;
  playAgain = ShowCStrMenu(16,136,CSTR_DO_WISH_PLAY_ANOTHER);
  if (playAgain == MENU_YES) {
    StopCurrentSound();
    lVar2 = -1;
  }
  else {
    ClearScreen();
    ShowCStrWindow(64,64,CSTR_THANK_GOODBYE);
    lVar2 = gVblCount;
    do {
      uVar1 = gVblCount;
      if (lVar2 + 300U <= uVar1) break;
      sVar3 = Button();
    } while (sVar3 == 0);
    StopCurrentSound();
    lVar2 = 1;
  }
  return lVar2;
}


// ===== ExpeditionReport @ 00016dea

/* The end of a famous expedition: the player's share of the plunder and
   the reputation it earns, level min(gPersonalGold10 ^ 0.7 / 40, 6).
   [source: retire.c]
   ---- analysis note:
   End of a famous expedition (Retire, gGameFlags bit 0): level = min(int(gPersonalGold10^0.7 / 40),
   6);
   CSt#258[1] 'Your share of the expedition's plunder is %u0 gold pieces ... reputation as %s
   captain.' with
   gPersonalGold10 and CSt#258[level + 2] ('a cautious and cowardly' .. 'a brave, bold, and
   fearless').
   Game rules, see analysis/game_rules.md */

void ExpeditionReport(void)

{
  int level;
  char *s;
  Handle text;
  double dVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  char phraseBuf [64];
  char formatBuf [192];
  undefined2 fortyLo;
  uint gold10;
  
  dVar1 = dicvt(0x28);
  uVar6 = (undefined2)((ulonglong)dVar1 >> 0x30);
  uVar7 = (undefined2)((ulonglong)dVar1 >> 0x20);
  uVar8 = (undefined2)((ulonglong)dVar1 >> 0x10);
  fortyLo = SUB82(dVar1,0);
                    /* 0x40333333_33333333 = 0.7 in the compiler's DEC-style double format (bias
                       128, hidden .1);
                       Ghidra's IEEE reading (19.2) is wrong. pow(gold10, 0.7) / 40.0 */
  uVar4 = 0x3333;
  uVar5 = 0x3333;
  uVar2 = 0x4033;
  uVar3 = 0x3333;
  dVar1 = ducvt(gPersonalGold10);
  dVar1 = pow(dVar1,(double)CONCAT62(CONCAT42(CONCAT22(uVar2,uVar3),uVar4),uVar5));
  dVar1 = drdiv(dVar1,(double)CONCAT62(CONCAT42(CONCAT22(uVar6,uVar7),uVar8),fortyLo));
  level = idcvt(dVar1);
                    /* level = min(level, 6) -> CSt#258[level + 2] */
  if (5 < level) {
    level = 6;
  }
  s = FormatIndString(phraseBuf,CSTL_RETIRE_REPUTATION,level + 2);
  uVar2 = (undefined2)((ulong)s >> 0x10);
  uVar3 = SUB42(s,0);
  gold10 = gPersonalGold10;
  s = FormatIndString(formatBuf,CSTL_RETIRE_REPUTATION,RREP_EXPEDITION);
  text = FormatCString(s,gold10,uVar2,uVar3);
  ShowTextWindowHandle(16,104,text);
  WaitClickToContinue(96,176);
  DisposeHandle(text);
  return;
}


// ===== RetirementReport @ 00016ec8

/* The retirement texts: ranks and land, wealth, reputation, then age,
   marriage, rescued relatives, wounds and the mood (3 * happiness).
   [source: retire.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void RetirementReport(short ranks,short years,double happiness)

{
  char *pcVar1;
  int iVar4;
  Handle ppcVar2;
  char *pcVar3;
  Handle format;
  long nation;
  double dVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  uint uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  short sVar12;
  undefined2 uVar13;
  double *right;
  short level;
  Handle part;
  Handle text;
  char rankFmt [16];
  char word [32];
  char rankTitle [96];
  char phrase [128];
  
  text = (Handle)0x0;
  if (ranks == 0) {
    sVar12 = RR_NO_RANK;
  }
  else {
    for (nation = 0; nation < 4; nation = nation + 1) {
      if (gRank[nation] != RANK_NONE) {
        pcVar1 = FormatIndString(rankTitle,CSTL_RANK_TITLES,(uint)gRank[nation]);
        uVar9 = (undefined2)((ulong)pcVar1 >> 0x10);
        uVar10 = SUB42(pcVar1,0);
        pcVar1 = FormatIndString(word,CSTL_NATION_ADJ_ARTICLE,(short)nation);
        uVar6 = (undefined2)((ulong)pcVar1 >> 0x10);
        uVar7 = SUB42(pcVar1,0);
        if (text == (Handle)0x0) {
          sVar12 = RR_FIRST_RANK;
        }
        else {
          sVar12 = RR_NEXT_RANK;
        }
        pcVar1 = FormatIndString(rankFmt,CSTL_RETIRE_RANK,sVar12);
        part = FormatCString(pcVar1,uVar6,uVar7,uVar9,uVar10);
        if (text == (Handle)0x0) {
          text = part;
        }
        else {
          AppendHandleToString(text,part);
          DisposeHandle(part);
        }
      }
    }
    sVar12 = RR_TITLE;
  }
  FormatIndString(word,CSTL_RETIRE_RANK,sVar12);
  level = (ranks * 5) / 2 + 4;
  if (0xb < level) {
    level = 0xb;
  }
  pcVar1 = FormatIndString(phrase,CSTL_RETIRE_RANK,level);
  ShowCStrWindowFormatted
            (8,8,CSTR_MAKING_MEMBER_COMMUNITY,(int)((ulong)word >> 0x10),(int)word,
             (int)((ulong)text >> 0x10),(int)text,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1);
  if (text != (Handle)0x0) {
    DisposeHandle(text);
  }
  WaitClickToContinue(96,176);
  uVar11 = 3;
  uVar13 = 0x1ccc;
  uVar6 = 3;
  uVar7 = 0x1cc4;
  dVar5 = ducvt((uint)gLand50Acres);
  dVar5 = dlmul(dVar5,(double *)CONCAT22(uVar6,uVar7));
  uVar6 = (undefined2)((ulonglong)dVar5 >> 0x30);
  uVar7 = (undefined2)((ulonglong)dVar5 >> 0x20);
  uVar9 = (undefined2)((ulonglong)dVar5 >> 0x10);
  uVar10 = SUB82(dVar5,0);
  dVar5 = ducvt(gPersonalGold10);
  dVar5 = dradd(dVar5,(double)CONCAT62(CONCAT42(CONCAT22(uVar6,uVar7),uVar9),uVar10));
  dVar5 = dldiv(dVar5,(double *)CONCAT22(uVar11,uVar13));
  dVar5 = sqrt(dVar5);
  level = idcvt(dVar5);
  if (6 < level) {
    level = 6;
  }
  if (gLand50Acres == 0) {
    part = (Handle)0x0;
  }
  else {
    iVar4 = (uint)gLand50Acres * 0x32;
    pcVar1 = FormatIndString(word,CSTL_RETIRE_WEALTH,RW_LAND);
    part = FormatCString(pcVar1,iVar4);
  }
  pcVar1 = FormatIndString(phrase,CSTL_RETIRE_WEALTH,level + 2);
  uVar9 = (undefined2)((ulong)pcVar1 >> 0x10);
  uVar10 = SUB42(pcVar1,0);
  uVar6 = (undefined2)((ulong)part >> 0x10);
  uVar7 = SUB42(part,0);
  uVar8 = gPersonalGold10;
  pcVar1 = FormatIndString(word,CSTL_RETIRE_WEALTH,RW_SENTENCE);
  text = FormatCString(pcVar1,uVar8,uVar6,uVar7,uVar9,uVar10);
  if (part != (Handle)0x0) {
    DisposeHandle(part);
  }
  ShowTextWindowHandle(16,48,text);
  DisposeHandle(text);
  WaitClickToContinue(96,176);
  level = (int)gFame / 4 + 1;
  if (6 < level) {
    level = 6;
  }
  if (level < 0) {
    level = 0;
  }
  pcVar1 = FormatIndString(phrase,CSTL_RETIRE_REPUTATION,level + 2);
  uVar6 = (undefined2)((ulong)pcVar1 >> 0x10);
  uVar7 = SUB42(pcVar1,0);
  pcVar1 = FormatIndString(word,CSTL_RETIRE_REPUTATION,RREP_CAREER);
  text = FormatCString(pcVar1,uVar6,uVar7);
  ShowTextWindowHandle(16,96,text);
  DisposeHandle(text);
  WaitClickToContinue(96,176);
  iVar4 = years + 0x19;
  ppcVar2 = GetCStr(CSTR_RETIRED_FROM_PRIVATEERING_AGE);
  text = FormatHandle(ppcVar2,iVar4);
  if (gMarried == 0) {
    FormatIndString(word,CSTL_RETIRE_BRIDE,RB_NO_BRIDE);
    iVar4 = strlen(word);
    PtrToHand(word,&part,(long)iVar4 + 1);
  }
  else {
    pcVar1 = FormatIndString(phrase,CSTL_RETIRE_BRIDE,gMarried + 1);
    uVar6 = (undefined2)((ulong)pcVar1 >> 0x10);
    uVar7 = SUB42(pcVar1,0);
    pcVar1 = FormatIndString(word,CSTL_RETIRE_BRIDE,RB_BRIDE);
    part = FormatCString(pcVar1,uVar6,uVar7);
  }
  AppendHandleToString(text,part);
  DisposeHandle(part);
  if (gLostRelative != 0) {
    FormatIndString(word,CSTL_NUMBER_WORDS,(uint)gLostRelative);
    if (('@' < word[0]) && (word[0] < '[')) {
      word[0] = word[0] + ' ';
    }
    if (gLostRelative == 1) {
      phrase[0] = '\0';
    }
    else {
      FormatIndString(phrase,CSTL_NUMBER_WORDS,NUMBER_WORDS_PLURAL);
    }
    pcVar1 = phrase;
    pcVar3 = word;
    ppcVar2 = GetCStr(CSTR_SUCCEEDED_RESCUING_MEMBER_FAMILY);
    part = FormatHandle(ppcVar2,(int)((ulong)pcVar3 >> 0x10),(int)pcVar3,
                        (int)((ulong)pcVar1 >> 0x10),(int)pcVar1);
    AppendHandleToString(text,part);
    DisposeHandle(part);
  }
  if (gWounds != 0) {
    if (gWounds < 6) {
      FormatIndString(word,CSTL_NUMBER_WORDS,(uint)gWounds);
      if (('@' < word[0]) && (word[0] < '[')) {
        word[0] = word[0] + ' ';
      }
    }
    else {
      NumToString((ulong)gWounds,word);
    }
    pcVar1 = word;
    if (gWounds - 1 < 2) {
      iVar4 = gWounds - 1;
    }
    else {
      iVar4 = 2;
    }
    pcVar3 = FormatIndString(phrase,CSTL_TIMES,iVar4);
    ppcVar2 = FormatCString(pcVar3,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1);
    uVar6 = (undefined2)((ulong)ppcVar2 >> 0x10);
    uVar7 = SUB42(ppcVar2,0);
    format = GetCStr(CSTR_WERE_WOUNDED);
    part = FormatHandle(format,uVar6,uVar7);
    DisposeHandle(ppcVar2);
    AppendHandleToString(text,part);
    DisposeHandle(part);
  }
  right = &happiness;
  dVar5 = dicvt(3);
  dVar5 = dlmul(dVar5,right);
  level = idcvt(dVar5);
  if (level < 0) {
    level = 0;
  }
  if (5 < level) {
    level = 5;
  }
  pcVar1 = FormatIndString(phrase,CSTL_RETIRE_MOOD,level + 1);
  uVar6 = (undefined2)((ulong)pcVar1 >> 0x10);
  uVar7 = SUB42(pcVar1,0);
  pcVar1 = FormatIndString(word,CSTL_RETIRE_MOOD,RM_SENTENCE);
  part = FormatCString(pcVar1,uVar6,uVar7);
  AppendHandleToString(text,part);
  DisposeHandle(part);
  ShowTextWindowHandle(16,112,text);
  DisposeHandle(text);
  WaitClickToContinue(96,176);
  return;
}


// ===== PiratePointsAndJob @ 0001751c

/* The Pirate Points: gold, land, ranks, fame, wife and family less wounds,
   scaled by the years left; then the list of the RETIRE_JOBS jobs with the one
   earned highlighted (*job), its picture and the score.  Returns the points.
   [source: retire.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short PiratePointsAndJob(short ranks,short years,short *job)

{
  ulong gold10;
  uint land50;
  int fameThenPoints;
  uint married;
  uint rescued;
  uint wounds;
  short sVar2;
  ColorIndex CVar3;
  char *pcVar1;
  char *format;
  Handle jobText;
  int v;
  int h;
  int index;
  double dVar4;
  MWCDouble *right;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  short narrow;
  Rect panel;
  Handle text;
  char buf [32];
  char jobName [32];
  char fmt [192];
  short noble;
  short jobIndex;
  short points;
  long score;
  
  gold10 = (ulong)gPersonalGold10;
  land50 = (uint)gLand50Acres;
  fameThenPoints = (int)gFame;
  married = (uint)gMarried;
  rescued = (uint)gLostRelative;
  wounds = (uint)gWounds;
  uVar9 = 3;
  uVar10 = 0x1cb4;
  dVar4 = dicvt(0x19 - years);
  uVar5 = (undefined2)((ulonglong)dVar4 >> 0x30);
  uVar6 = (undefined2)((ulonglong)dVar4 >> 0x20);
  uVar7 = (undefined2)((ulonglong)dVar4 >> 0x10);
  uVar8 = SUB82(dVar4,0);
  right = &dv_330;
  dVar4 = dlcvt(((ulong)(rescued * 1000) +
                (ulong)(married * 1000) +
                (long)(fameThenPoints * 200) + (long)(ranks * 500) + land50 * 0x32 + gold10) -
                (ulong)(wounds * 1000));
  dVar4 = dldiv(dVar4,(double *)right);
  dVar4 = drmul(dVar4,(double)CONCAT62(CONCAT42(CONCAT22(uVar5,uVar6),uVar7),uVar8));
  dVar4 = dldiv(dVar4,(double *)CONCAT22(uVar9,uVar10));
  fameThenPoints = idcvt(dVar4);
  if (fameThenPoints < 1) {
    jobIndex = 0x14 - fameThenPoints / 10;
    if (0x17 < jobIndex) {
      jobIndex = 0x17;
    }
  }
  else {
    jobIndex = 0x13 - fameThenPoints / 5;
    if (jobIndex < 0) {
      jobIndex = 0;
    }
  }
  *job = jobIndex;
  ClearScreen();
  panel.right = 319;
  panel.left = 186;
  panel.top = 0;
  panel.bottom = 199;
  FillRectColor(&panel,gThePort->bkColor);
  narrow = 1;
  sVar2 = RandomFrameStyle();
                    /* narrow = 1: pushed at 0x17692 before the RandomFrameStyle() call
                       (right-to-left argument order), i.e. DrawWindowFrameEx(&r,
                       RandomFrameStyle(), 1). */
  DrawWindowFrameEx(&panel,sVar2,narrow);
  h = panel.left + 9;
  v = panel.top + 11;
  for (index = 0; index < 0x18; index = index + 1) {
    if (index == jobIndex) {
      CVar3 = COLOR_BLUE;
    }
    else {
      CVar3 = COLOR_TEXT;
    }
    gThePort->fgColor = CVar3;
    if (index == 0x17) {
      h = h + 1;
      v = v + -1;
    }
    MoveTo(h,v);
    FormatIndString(buf,CSTL_RETIRE_JOBS,index);
    DrawCString(buf);
    v = v + 8;
  }
  gThePort->fgColor = COLOR_TEXT;
  noble = (fameThenPoints + -100) / 0x14;
  if (4 < noble) {
    noble = 4;
  }
  FormatIndString(jobName,CSTL_RETIRE_JOBS,jobIndex);
  if (('@' < jobName[0]) && (jobName[0] < '[')) {
    jobName[0] = jobName[0] + ' ';
  }
  if (noble < 0) {
    uVar5 = 0;
    uVar6 = 0;
  }
  else {
    pcVar1 = FormatIndString(buf,CSTL_RETIRE_NOBILITY,noble + 1);
    uVar5 = (undefined2)((ulong)pcVar1 >> 0x10);
    uVar6 = SUB42(pcVar1,0);
  }
  pcVar1 = jobName;
  format = FormatIndString(fmt,CSTL_RETIRE_NOBILITY,RN_SENTENCE);
  jobText = FormatCString(format,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1,uVar5,uVar6);
  gWrapWidth = 162;
  ShowTextWindowHandle(0,0,jobText);
  DisposeHandle(jobText);
  PreloadResource(RT_CSTR,CSTR_PIRATE_POINTS);
  PreloadResource(RT_ANIM,jobIndex + ANIM_ADVISOR);
  SelectSound(TUNE_GROUP_TITLE,0);
  if ((fameThenPoints < 0) || (9 < fameThenPoints)) {
    sVar2 = 0xb;
  }
  else {
    sVar2 = 0xe;
  }
  ShowCStrWindowFormatted(sVar2,179,CSTR_PIRATE_POINTS,fameThenPoints);
  DrawPicture(16,55,jobIndex + ANIM_ADVISOR);
  PlaySelectedSound(TUNE_GROUP_KEEP,-1);
  do {
    GetNextEventHotkeys(-1,&gEvent);
  } while (gEvent.what != MOUSE_DOWN);
  return fameThenPoints;
}


// ===== NearestTown @ 0001788e

/* Index of the town among gCities[0 .. count - 1] with the smallest
   |dx| + |dy| to (x, y).  count <= 0 returns an undefined value.
   [source: steer.c]
   ---- analysis note:
   Index of the town among gCities[0 .. count - 1] with the smallest |dx| + |dy| to (x, y).
   best (-2(A6)) is set only inside the loop: count <= 0 (signed) returns stack garbage.
   Game rules, see analysis/game_rules.md */

short NearestTown(ushort x,ushort y,short count)

{
  int dx;
  int dy;
  uint bestDist;
  int i;
  City *cityAddr;
  short best;
  
  bestDist = 0xffff;
  cityAddr = gCityData.cities;
  for (i = 0; i < count; i = i + 1) {
    if (cityAddr->y < y) {
      dy = -(cityAddr->y - y);
    }
    else {
      dy = cityAddr->y - y;
    }
    if (cityAddr->x < x) {
      dx = -(cityAddr->x - x);
    }
    else {
      dx = cityAddr->x - x;
    }
    if ((uint)(dy + dx) < bestDist) {
      bestDist = dy + dx;
      best = i;
    }
    cityAddr = cityAddr + 1;
  }
  return best;
}


// ===== Atan2 @ 00017912

/* Angle of (dx, dy), 0x200 per full turn: 0 for +dy, 0x80 for +dx,
   0x100 for -dy, 0x180 for -dx.  A polynomial approximation of the
   arc tangent in 16-bit fixed point (0x4000 = 1, 0x10000 per turn).
   [source: steer.c]
   ---- analysis note:
   Angle of (dx, dy), 0x200 per full turn: 0 for +dy, 0x80 for +dx, 0x100 for -dy, 0x180 for -dx
   (polynomial approximation, 16-bit fixed point).
   Game rules, see analysis/game_rules.md */

short Atan2(short dx,short dy)

{
  bool bVar1;
  int iVar4;
  long lVar2;
  int iVar5;
  long lVar3;
  
  if (dx == 0) {
    if (dy < 1) {
      return 0x100;
    }
    return 0;
  }
  if (dy == 0) {
    if (dx < 1) {
      return 0x180;
    }
    return 0x80;
  }
  if (dy < 0) {
    iVar5 = -dy;
  }
  else {
    iVar5 = dy;
  }
  if (dx < 0) {
    iVar4 = -dx;
  }
  else {
    iVar4 = dx;
  }
  if (iVar5 < iVar4) {
    if (dy < 0) {
      iVar5 = -dy;
    }
    else {
      iVar5 = dy;
    }
    if (dx < 0) {
      iVar4 = -dx;
    }
    else {
      iVar4 = dx;
    }
    bVar1 = true;
  }
  else {
    if (dx < 0) {
      iVar5 = -dx;
    }
    else {
      iVar5 = dx;
    }
    if (dy < 0) {
      iVar4 = -dy;
    }
    else {
      iVar4 = dy;
    }
    bVar1 = false;
  }
  lVar2 = lrdiv((long)iVar5 << 0xe,(long)iVar4);
  iVar5 = (int)lVar2;
  lVar2 = (long)iVar5;
  if (SBORROW2(iVar5,0x1333) == (long)((ulong)(iVar5 + 0xeccd) << 0x10) < 0) {
    iVar5 = iVar5 + -0x1333;
  }
  else {
    iVar5 = -(iVar5 + -0x1333);
  }
  lVar3 = lrmul((long)iVar5,0xb00);
  lVar2 = lrmul(0x2800 - (lVar3 >> 0xe),lVar2);
  iVar5 = (int)(lVar2 >> 0xe);
  if (dx < 1) {
    if (0 < dy) {
      if (bVar1) {
        iVar5 = iVar5 + -0x4000;
      }
      else {
        iVar5 = -iVar5;
      }
      goto LAB_00017a9e;
    }
    if (!bVar1) {
      iVar5 = iVar5 + -0x8000;
      goto LAB_00017a9e;
    }
    iVar4 = -0x4000;
  }
  else if (dy < 1) {
    if (bVar1) {
      iVar5 = iVar5 + 0x4000;
      goto LAB_00017a9e;
    }
    iVar4 = -0x8000;
  }
  else {
    if (!bVar1) goto LAB_00017a9e;
    iVar4 = 0x4000;
  }
  iVar5 = iVar4 - iVar5;
LAB_00017a9e:
  return iVar5 >> 7;
}


// ===== InitBattleStruct @ 00017aac

/* Sets up the shared tail of an engine block (the A5 offsets and the enemy
   skill) after clearing the block (not for gVoyageState) and the move
   history; then flushes the events and centres the mouse.  battle == 0
   only does the reset.
   [source: steer.c]
   ---- analysis note:
   Clears block (0x28 longs, not for gVoyageState) and the move history (0x20 longs), fills the
   shared tail (A5 offsets, skill), flushes events and centres the mouse. block == NULL only does
   the reset.
   Game rules, see analysis/game_rules.md */

void InitBattleStruct(EngineBlock *battle,long specialSkill,long level)

{
  long i;
  EngineBlock *pEVar1;
  LandUnit *pLVar2;
  Point center;
  
  if (battle != (EngineBlock *)0x0) {
    if ((VoyageState *)battle != &gVoyageState) {
      pEVar1 = battle;
      for (i = 0; i < 0x28; i = i + 1) {
        pEVar1->engineData[0] = 0;
        pEVar1 = (EngineBlock *)(pEVar1->engineData + 1);
      }
    }
    gVoyageResume = '\0' < (char)gVoyageResume;
    pLVar2 = gMoveHistory_gLandUnits;
    for (i = 0; i < 0x20; i = i + 1) {
      pLVar2->x = 0;
      pLVar2->y = 0;
      pLVar2 = (LandUnit *)&pLVar2->men;
    }
    battle->mainOfs = 0x2788;
    battle->spriteFrameOfs = 0x6772;
    battle->moveHistoryOfs = 0x680e;
    battle->resultOfs = 0x6ca0;
    battle->citiesOfs = 0x1eb8;
    i = (level + (ulong)gDifficulty) - (long)(int)(uint)((ulong)gSpecialSkill == specialSkill);
    if (i < 0) {
      i = 0;
    }
    if (4 < i) {
      i = 4;
    }
    battle->skill = (short)i;
    battle->partyOfs = 0x2f3;
    battle->hiddenSitesOfs = 0x32aa;
  }
  gMouseRef.v = -1;
  gMouseRef.h = -1;
  FlushEvents();
  gFirePressed = false;
  gSteerDir = 0;
  center.h = 160;
  center.v = 100;
  GlobalToLocal(&center);
  SetMousePosition(&center);
  return;
}


// ===== MouseMoveDirection @ 00017c2a

/* Modes STEER_MODE_MOUSE_POS / STEER_MODE_MOUSE_MOVE: the signs of the mouse movement since
   gMouseRef (-1 / 0 / +1
   per axis, gSteerDir set).  Without movement the mouse is re-centred.
   STEER_MODE_MOUSE_POS returns the (re-centred) position instead of the signs.
   [source: steer.c]
   ---- analysis note:
   Mode 0/1: (dx, dy) signs of the mouse movement since gMouseRef (-1/0/+1, gSteerDir bits set);
   without movement the mouse is re-centred at (160, 100). mode 0 returns the (re-centred) position
   instead of the signs.
   Named: direction (-1/0/1 per axis) of the mouse movement since the last call, re-centres the
   mouse */

Point MouseMoveDirection(Point where,short mode)

{
  Point dir;
  
  if ((gMouseRef.h == -1) && (gMouseRef.v == -1)) {
    dir.h = 0;
    dir.v = 0;
    gSteerDir = 0;
  }
  else {
    SubPt(gMouseRef,&where);
    gSteerDir = 0;
    if ((long)where < 0) {
      dir.h = -1;
      gSteerDir = STEER_LEFT;
    }
    else if (0 < where.h) {
      dir.h = 1;
      gSteerDir = STEER_RIGHT;
    }
    if (where.v < 0) {
      dir.v = -1;
      gSteerDir = gSteerDir | STEER_UP;
    }
    else if (0 < where.v) {
      dir.v = 1;
      gSteerDir = gSteerDir | STEER_DOWN;
    }
  }
  if (dir == (Point)0x0) {
    where.h = 160;
    where.v = 100;
    GlobalToLocal(&where);
    SetMousePosition(&where);
    gMouseRef = where;
  }
  else {
    gMouseRef = gEvent.where;
  }
  if (mode == 0) {
    dir = where;
  }
  return dir;
}


// ===== MouseZoneDirection @ 00017d0e

/* Modes STEER_MODE_ZONE_KEYS / STEER_MODE_ZONE: the direction from the screen third the mouse is in
   (x < 107 / < 214, y < 66 / <= 132), gSteerDir set.
   [source: steer.c]
   ---- analysis note:
   Modes -1/3: (dx, dy) from the screen third the mouse is in (x < 107 / < 214, y < 66 / < 133),
   gSteerDir bits set.
   Named: direction from the screen third the mouse is in */

Point MouseZoneDirection(Point where)

{
  LocalToGlobal(&where);
  gSteerDir = 0;
  if (where.h < 107) {
    where.h = -1;
    gSteerDir = STEER_LEFT;
  }
  else if (where.h < 214) {
    where.h = 0;
  }
  else {
    where.h = 1;
    gSteerDir = STEER_RIGHT;
  }
  if (where.v < 66) {
    where.v = -1;
    gSteerDir = gSteerDir | STEER_UP;
  }
  else if (where.v < 133) {
    where = (Point)((ulong)(uint)where.h << 0x10);
  }
  else {
    where.v = 1;
    gSteerDir = gSteerDir | STEER_DOWN;
  }
  gMouseRef = gEvent.where;
  return where;
}


// ===== MouseHeadingTurn @ 00017d9e

/* Mode STEER_MODE_HEADING: gMouseHeading = the heading from the screen centre to the mouse
   (a multiple of 16); returns (turn, 0), the turn -1 / 0 / +1 from heading
   towards it (gSteerDir left / none / right).
   [source: steer.c]
   ---- analysis note:
   Mode 2: gMouseHeading = heading from the screen centre (160, 100) to the mouse (multiple of 16);
   returns (turn, 0), turn -1 / 0 / +1 towards it from heading (gSteerDir 1 / 0 / 2).
   Named: heading from the screen centre to the mouse (Atan2) and the turn direction towards it */

Point MouseHeadingTurn(Point where,short heading)

{
  int dx;
  short sVar4;
  Point PVar3;
  Point PVar2;
  Point PVar1;
  
  LocalToGlobal(&where);
  dx = where.h + -160;
  where.v = where.v + -100;
  where.h = dx;
  sVar4 = Atan2(dx,-where.v);
  gMouseHeading = (char)(sVar4 >> 1) + 8U & 0xf0;
  if ((uint)heading < 0x80) {
    if (((uint)gMouseHeading <= (uint)heading) || (heading + 0x80U < (uint)gMouseHeading)) {
LAB_00017e30:
      if ((uint)gMouseHeading == heading) {
        PVar3.h = 0;
        PVar3.v = 0;
        gSteerDir = 0;
        return PVar3;
      }
      PVar2.h = -1;
      PVar2.v = 0;
      gSteerDir = STEER_LEFT;
      return PVar2;
    }
  }
  else if (((uint)gMouseHeading <= (uint)heading) && (heading - 0x80U < (uint)gMouseHeading))
  goto LAB_00017e30;
  gSteerDir = STEER_RIGHT;
  PVar1.h = 1;
  PVar1.v = 0;
  return PVar1;
}


// ===== GetSteeringInput @ 00017e5c

/* The steering input of the scene modes (STEER_MODE_...): -1 / 3 screen zone,
   0 / 1 mouse movement, 2 heading.  MOUSE_DOWN / MOUSE_UP set gFirePressed,
   Space pauses, a right click in mode 2 during the sea battle gives (0, -1) and on the
   next call (0, +1).  The steering keys win over the mouse; in mode 2 a key
   turns gMouseHeading by 16 and moves the mouse there.
   [source: steer.c]
   ---- analysis note:
   Steering input for the scene modes (mode -1/3 zone, 0/1 movement, 2 heading). Events: mouseDown /
   mouseUp set gFirePressed, Space pauses (PauseGame), a right click (event 12) in mode 2 during the
   sea battle gives (0, -1) and on the next call (0, +1) (gRightClickPulse). Steering keys
   (ReadSteeringKeys) win over the mouse; in mode 2 a key turns gMouseHeading by 16 and moves the
   mouse there.
   Named: combined mouse/keyboard/joystick steering input for the scene modes (space = pause) */

Point GetSteeringInput(SteerMode mode,short heading)

{
  SceneMode SVar1;
  short sVar2;
  Point mousePos;
  Point dir;
  Point down;
  Point none;
  Point up;
  
  if (gRightClickPulse != 0) {
    if (((gRightClickPulse == 1) && (mode == STEER_MODE_HEADING)) &&
       (SVar1 = GetSceneMode(), SVar1 == SCENE_SEA_BATTLE)) {
      gRightClickPulse = 2;
      goto LAB_00017e8c;
    }
    gRightClickPulse = 0;
    if ((mode == STEER_MODE_HEADING) && (SVar1 = GetSceneMode(), SVar1 == SCENE_SEA_BATTLE)) {
      down.h = 0;
      down.v = 1;
      gSteerDir = gSteerDir | STEER_DOWN;
      return down;
    }
  }
  sVar2 = GetNextEventHotkeys(-1,&gEvent);
  if (sVar2 != 0) {
    switch(gEvent.what) {
    case MOUSE_DOWN:
      gFirePressed = true;
      break;
    case MOUSE_UP:
      gFirePressed = false;
      break;
    case KEY_DOWN:
      if ((char)gEvent.message == ' ') {
        PauseGame();
        none.h = 0;
        none.v = 0;
        gFirePressed = false;
        gSteerDir = 0;
        return none;
      }
      break;
    case RIGHT_DOWN:
      if ((mode == STEER_MODE_HEADING) && (SVar1 = GetSceneMode(), SVar1 == SCENE_SEA_BATTLE)) {
        gRightClickPulse = 1;
LAB_00017e8c:
        up.h = 0;
        up.v = -1;
        gSteerDir = gSteerDir | STEER_UP;
        return up;
      }
    }
  }
  sVar2 = ReadSteeringKeys(&gEvent,&dir);
  if (sVar2 == 0) {
    switch(mode) {
    case STEER_MODE_MOUSE_POS:
    case STEER_MODE_MOUSE_MOVE:
      dir = MouseMoveDirection(gEvent.where,mode);
      break;
    case STEER_MODE_HEADING:
      dir = MouseHeadingTurn(gEvent.where,heading);
      break;
    case STEER_MODE_ZONE_KEYS:
    case STEER_MODE_ZONE:
      dir = MouseZoneDirection(gEvent.where);
    }
  }
  else {
    if ((mode == STEER_MODE_HEADING) && ((heading + 8U & 0xfff0) == (uint)gMouseHeading)) {
      gMouseHeading = (char)(dir.h << 4) + gMouseHeading;
      sVar2 = CosMul((uint)gMouseHeading,-100);
      mousePos.v = sVar2 + 100;
      sVar2 = SinMulThunk((uint)gMouseHeading,100);
      mousePos.h = sVar2 + 160;
    }
    else {
      if (mode != STEER_MODE_ZONE_KEYS) {
        return dir;
      }
      mousePos.h = 160;
      mousePos.v = 100;
    }
    GlobalToLocal(&mousePos);
    SetMousePosition(&mousePos);
  }
  return dir;
}


// ===== ReadSteeringKeys @ 0001807e

/* Looks for the first held key of gSteerKeys (IsKeyInMap wants the scan
   code with its low 3 bits flipped): sets gSteerDir and *delta and returns 1;
   none held returns 0.  gFirePressed is set when that key has no direction
   (keypad 5), when keypad 5 is down, or when Shift is.
   [source: steer.c]
   ---- analysis note:
   Looks for the first held key of gSteerKeys (scan codes with the low 3 bits flipped for
   IsKeyInMap): sets gSteerDir and *delta = (dx, dy) and returns 1; none held -> 0. gFirePressed = 1
   when that key has no direction (keypad 5), when IsKeyInMap(keys, 0x6C) - unflipped, so scan code
   0x6B, keypad 5 again - or when Shift is down (ev->modifiers & 0x200).
   Named: checks the 13 steering keys (table 0x37466) in the key map; sets the fire flag 0x3a49e */

short ReadSteeringKeys(EventRecord *ev,Point *delta)

{
  short sVar1;
  long i;
  SteerKey *pSVar2;
  KeyMap keys;
  
  GetKeys(&keys);
  i = 0;
  pSVar2 = gSteerKeys;
  while( true ) {
    if (0xc < i) {
      return 0;
    }
    sVar1 = IsKeyInMap(&keys,-(((int)(char)pSVar2->scanCode & 7U) - 7) |
                             (int)(char)pSVar2->scanCode & 0xf8U);
    if (sVar1 != 0) break;
    i = i + 1;
    pSVar2 = pSVar2 + 1;
  }
  gSteerDir = pSVar2->steerDir;
  sVar1 = pSVar2->dy;
  delta->h = pSVar2->dx;
  delta->v = sVar1;
  if (((gSteerDir == 0) || (sVar1 = IsKeyInMap(&keys,0x6c), sVar1 != 0)) ||
     ((ev->modifiers & MOD_SHIFT) != MOD_NONE)) {
    gFirePressed = true;
  }
  else {
    gFirePressed = false;
  }
  return 1;
}


// ===== PauseGame @ 00018122

/* Space: sound off, the mouse to the centre, the pause cursor; waits for
   Space again, then restores the cursor, the mouse and the sound.
   [source: steer.c]
   ---- analysis note:
   Space: sound 10, mouse to the centre, pause cursor, waits for Space again, restores cursor, mouse
   and sound (11).
   Named: sound off, special cursor, waits for SPACE, restores cursor/mouse, sound on */

void PauseGame(void)

{
  short level;
  SceneMode SVar1;
  short sVar2;
  undefined2 uVar3;
  Point centre;
  Point savedMouse;
  short cursorLevel;
  EventRecord ev;
  
  level = GetCursorLevel();
  SVar1 = GetSceneMode();
  PlaySound(SND_OFF);
  GetMouse(&savedMouse);
  GlobalToLocal(&savedMouse);
  centre.h = 160;
  centre.v = 100;
  SetMousePosition(&centre);
  if ((SVar1 == SCENE_MELEE) || (SVar1 == SCENE_SUNSIGHT)) {
    uVar3 = 0x6708;
  }
  else {
    uVar3 = 0x6570;
  }
  SetCursor((Cursor *)CONCAT22(3,uVar3));
  ShowCursor();
  do {
    do {
      sVar2 = GetNextEventHotkeys(8,&ev);
    } while (sVar2 == 0);
  } while ((char)ev.message != ' ');
  FlushEvents();
  InitCursor();
  if (level < 0) {
    HideCursor();
  }
  SetMousePosition(&savedMouse);
  PlaySound(SND_ON);
  return;
}


// ===== IsFireButton @ 00018208

/* The fire button flag.
   [source: steer.c]
   ---- analysis note:
   Returns gFirePressed.
   Named: returns the fire/button flag 0x3a49e */

char IsFireButton(void)

{
  return gFirePressed;
}


// ===== PlayCareer @ 00018218

/* Runs one career: after loading a game, rebuilds the derived state; a
   famous expedition starts in the travel menu, otherwise at sea.
   [source: career.c]
   ---- analysis note:
   Named: runs one career: after a load restores state (0x18284) and either opens the travel menu or
   starts a new expedition, then GameMainLoop (called from main) */

void PlayCareer(void)

{
  CareerState state;
  
  if ((gGameFlags & GF_CONTINUE_CAREER) == GF_NONE) {
    RestoreStateAfterLoad();
  }
  if ((gGameFlags & (GF_LOADED_GAME|GF_FAMOUS_EXPEDITION)) == GF_FAMOUS_EXPEDITION) {
    TravelMenu();
    state = CAREER_AT_SEA;
  }
  else {
    gVoyageResume = gGameFlags != GF_NONE;
    if ((gGameFlags & GF_CONTINUE_CAREER) != GF_NONE) {
      gGameFlags = gGameFlags & (GF_LOADED_GAME|GF_FAMOUS_EXPEDITION);
      NewExpedition();
    }
    state = CAREER_IN_TOWN;
  }
  GameMainLoop(state);
  return;
}


// ===== RestoreStateAfterLoad @ 00018284

/* Rebuilds the state a saved game does not hold: town count, date (from
   the last log entry), the name of the second cargo, the current city,
   morale and the party's location.
   [source: career.c]
   ---- analysis note:
   Named: rebuilds derived state from a loaded save: town count, date from the last log entry,
   second-cargo CStr 0x4b-0x4d, current city, morale */

void RestoreStateAfterLoad(void)

{
  CStrId id;
  
  gTownCount = gCityData.cityCount + -2;
  gYearsInEra = gLog[gLogCount + -1].day / 0x168;
  gDay = gLog[gLogCount + -1].day % 0x168;
  if (gLog[gLogCount + -1].type == LOG_SAVED) {
    gLogCount = gLogCount + -1;
  }
  if (gEra < ERA_1640) {
    if (gEra < ERA_1600) {
      id = CSTR_HIDES;
    }
    else {
      id = CSTR_TOBACCO;
    }
  }
  else {
    id = CSTR_SUGAR;
  }
  gCargo2Name = GetCStr(id);
  HNoPurge(gCargo2Name);
  gCurrentCityIndex = (uint)gSavedCityIndex;
  gCurrentCity = gCityData.cities + (int)gCurrentCityIndex;
  ComputeMorale();
  ClearScreen();
  gCityNation = (uint)gCurrentCity->nation;
  if ((gGameFlags & (GF_LOADED_GAME|GF_FAMOUS_EXPEDITION)) == GF_FAMOUS_EXPEDITION) {
    gPartyLocation = LOC_AT_SEA;
  }
  else {
    gPartyLocation = LOC_IN_PORT;
  }
  if ((gGameFlags & GF_LOADED_GAME) == GF_NONE) {
    gMerchantGold = 0xffff;
    gLastVisitedCity = -1;
  }
  return;
}


// ===== GameMainLoop @ 000183b4

/* The career loop: sail (CAREER_AT_SEA) until a town is reached, then the
   town menu, until CAREER_OVER.  CheckCareerOver longjmps back here.
   [source: career.c]
   ---- analysis note:
   Named: setjmp(0x37d3c) loop: SailVoyage -> CheckCrewAndHold -> ArriveAtTown -> ShowTownArrival ->
   TownMenu -> LeaveTown until 0xff */

void GameMainLoop(CareerState state)

{
  int iVar1;
  
  iVar1 = setjmp(gCareerJmpBuf);
  if (iVar1 == 0) {
    while (state != CAREER_OVER) {
      while (state == CAREER_AT_SEA) {
        SailVoyage();
        CheckCrewAndHold();
        state = ArriveAtTown();
      }
      ShowTownArrival();
      state = TownMenu();
      if (state != CAREER_OVER) {
        LeaveTown();
      }
      gAnimsRunning = false;
    }
  }
  return;
}


// ===== ComputeMorale @ 0001841a

/* Morale = 2 sqrt(gold / crew) - discontent + 4 - difficulty.
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void ComputeMorale(void)

{
  int iVar1;
  double dVar2;
  double dVar3;
  
  dVar2 = ducvt(gParty.crew);
  dVar3 = ducvt(gParty.gold10);
  dVar2 = drdiv(dVar3,dVar2);
  dVar2 = sqrt(dVar2);
  dVar3 = dicvt(2);
  dVar2 = drmul(dVar3,dVar2);
  iVar1 = idcvt(dVar2);
  gParty.morale = (((char)iVar1 - gDiscontent) + '\x04') - gDifficulty;
  return;
}


// ===== HealthLevel @ 000184aa

/* Health index for CSt#8 (fine, good, fair, poor):
   (gWounds + years) / (3 + (gSpecialSkill == SKILL_MEDICINE)), at most 3.
   [source: career.c]
   ---- analysis note:
   Health index for CSt#8 (fine, good, fair, poor): (gWounds + gYearsInEra - gYearsElapsed) /
   (3 + (gSpecialSkill == 5)), capped at 3. No arguments.
   Game rules, see analysis/game_rules.md */

short HealthLevel(void)

{
  ushort level;
  
  level = ((uint)gWounds + (gYearsInEra - (uint)gYearsElapsed)) /
          ((gSpecialSkill == SKILL_MEDICINE) + 3);
  if (3 < (int)level) {
    level = 3;
  }
  return level;
}


// ===== BuildShipListText @ 00018504

/* A text handle: CStr headerCStr (0: none), then one line per ship,
   "  " + its type name (+ " (damaged)").  Type 5 is named 8 before era 4.
   [source: career.c]
   ---- analysis note:
   Text handle: CStr headerCStr (0 = none), then per ship "  " + CSt#11[type]
   (+ CSt#11[10] '(damaged)') + "\r". Type 5 uses name 8 before era 4. */

Handle BuildShipListText(Party *party,CStrId headerCStr)

{
  char *s;
  uint i;
  Ship *ship;
  char buf [128];
  byte nameIndex;
  Handle text;
  
  if (headerCStr == 0) {
    text = NewHandle(0);
  }
  else {
    text = GetCStr(headerCStr);
    HandToHand(&text);
  }
  ship = party->ships;
  for (i = 0; i < party->shipCount; i = i + 1) {
    nameIndex = ship->type;
    if ((nameIndex == 5) && (gEra < ERA_1640)) {
      nameIndex = 8;
    }
    AppendCStringToHandle(text,sListIndent);
    s = FormatIndString(buf,CSTL_SHIP_TYPES,(uint)nameIndex);
    AppendCStringToHandle(text,s);
    if (ship->damage != 0) {
      s = FormatIndString(buf,CSTL_SHIP_TYPES,SHIP_NAME_DAMAGED);
      AppendCStringToHandle(text,s);
    }
    AppendCStringToHandle(text,sListNewline);
    ship = ship + 1;
  }
  return text;
}


// ===== AdvanceDays @ 0001861a

/* Lets days pass.  Each new month runs MonthlyUpdate (its window at
   (boxX, boxY)) and recomputes morale; at sea a low morale brings a
   warning or a mutiny (a duel with the lieutenant).
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void AdvanceDays(short days,short boxX,short boxY)

{
  int month;
  short cursorLevel;
  CStrId message;
  
  month = gDay / 0x1e;
  gDay = days + gDay;
  if (gDay / 0x1e != month) {
    while (gMonth = month + 1, gMonth <= gDay / 0x1e) {
      MonthlyUpdate(boxX,boxY);
      ComputeMorale();
      if ((gPartyLocation == LOC_AT_SEA) && (gParty.crew != 1)) {
        cursorLevel = GetCursorLevel();
        ShowCursor();
        if (gParty.morale < -3) {
          ClearScreen();
          ShowCStrWindow(32,32,CSTR_LIEUTENANT_CONFRONTS_QUARTERDECK_CAPTAIN);
          WaitClickToContinue(96,176);
          CrewLeaves(gParty.crew / 3);
          Duel(ANIM_DECK,OPP_MUTINEER,NATION_UNKNOWN,1);
          gFame = gFame + -4;
        }
        else if (gParty.morale < 0) {
          ClearScreen();
          if (gDiscontent < 0xc) {
            message = CSTR_SAILING_MASTER_WARNS_MEN;
          }
          else {
            message = CSTR_SAILING_MASTER_WARNS_WEVE;
          }
          ShowCStrWindow(8,32,message);
          WaitClickToContinue(96,176);
        }
        if (cursorLevel < 0) {
          HideCursor();
        }
      }
      month = gMonth;
      if ((gPartyLocation & LOC_IN_PORT) == LOC_AT_SEA) {
        gVisitFlags = VF_NONE;
      }
    }
    if (0x167 < gDay) {
      gDay = gDay + -0x168;
      gYearsInEra = gYearsInEra + 1;
    }
    gMonth = gDay / 0x1e;
  }
  return;
}


// ===== ShowShipsLog @ 000187c0

/* Shows the last 19 log entries: mode 0 the ship's log, otherwise the
   news (tavern / ship's news: only the news entries since the last
   encounter).  First checks the protection code with a CRC.
   [source: career.c]
   ---- analysis note:
   Named: CSt# 0x1e "Ship's log / Tavern news / Ship's news" + up to 19 log entries formatted with
   CSt# 0x80 (mode 0 = log) */

void ShowShipsLog(LogPage mode)

{
  byte bVar1;
  LogType8 LVar2;
  ushort crc;
  int i;
  char *pcVar3;
  char *pcVar4;
  uint idx;
  CStListId list;
  int shown;
  LogEntry *e;
  Handle text;
  Handle dated;
  Handle line;
  char word [8];
  char entryText [24];
  char name [32];
  char format [32];
  int dayOfMonth;
  bool notNews;
  
  shown = 0;
                    /* Tamper check: CRC16(CRC16_Words 0x1f51a, 66 words, init 0x0110, poly 0x1964)
                       must be 0xBDC8, else Pterm(2). */
  crc = CRC16_Args((ushort *)CRC16_Words,crc_code_words,0x110,0x1964);
  if (crc != 0xbdc8) {
                    /* WARNING: Subroutine does not return */
    Pterm(2);
  }
  FormatIndString(word,CSTL_LOG_HEADERS,mode);
  i = strlen(word);
  PtrToHand(word,&text,(long)i + 1);
  FormatIndString(format,CSTL_LOG_ENTRIES,0);
  if (gLogCount < 0x13) {
    i = 0;
  }
  else {
    i = gLogCount + -0x13;
  }
  e = gLog + i;
  do {
    if (gLogCount <= i) {
      if (shown == 0) {
        pcVar3 = FormatIndString(word,CSTL_LOG_HEADERS,LOG_PAGE_EMPTY);
        AppendCStringToHandle(text,pcVar3);
      }
      HLock(text);
      gWrapWidth = 296;
      ShowTextWindow(0,0,*text);
      DisposeHandle(text);
      WaitClickToContinue(96,176);
      return;
    }
    LVar2 = e->type & LOG_TYPE_MASK;
    idx = (uint)LVar2;
    if (mode != LOG_PAGE_LOG) {
      if (LVar2 == LOG_TOWN_CAPTURED) {
        idx = 0x13;
      }
      else if (LVar2 == LOG_PLUNDERED) {
        idx = 0xf;
      }
    }
    if ((idx < 10) || (0x13 < idx)) {
      notNews = true;
    }
    else {
      notNews = false;
    }
    if (((notNews) && (mode != LOG_PAGE_LOG)) ||
       ((!notNews && ((uint)gLastEncounterDay < (uint)e->day)))) goto LAB_000188de;
    pcVar3 = FormatIndString(entryText,CSTL_LOG_ENTRIES,idx);
    dayOfMonth = e->day % 0x1e + 1;
    pcVar4 = FormatIndString(word,CSTL_MONTHS_SHORT,(e->day % 0x168) / 0x1e);
    dated = FormatCString(format,(int)((ulong)pcVar4 >> 0x10),(int)pcVar4,dayOfMonth,pcVar3);
    switch(idx) {
    case 1:
    case 3:
    case 0xb:
    case 0xc:
    case 0xd:
    case 0xe:
    case 0xf:
    case 0x14:
    case 0x15:
    case 0x17:
    case 0x1c:
    case 0x1d:
    case 0x1f:
    case 0x20:
    case 0x21:
    case 0x23:
      if (gTownCount <= e->param) goto switchD_00018958_caseD_1b;
      pcVar3 = gCityData.cities[(int)(uint)e->param].name;
      goto LAB_0001898c;
    case 2:
      pcVar3 = FormatIndString(name,CSTL_RANK_TITLES,e->param & 0x3f);
      bVar1 = e->param >> 6;
      goto LAB_000189c8;
    case 4:
    case 5:
    case 6:
      FormatIndString(name,CSTL_SHIP_TYPES,e->param & 0xf);
      if (('@' < name[0]) && (name[0] < '[')) {
        name[0] = name[0] + ' ';
      }
      pcVar3 = name;
      bVar1 = e->param >> 4;
LAB_000189c8:
      idx = (uint)bVar1;
      list = CSTL_NATION_ADJ_ARTICLE;
LAB_000189cc:
      pcVar4 = FormatIndString(word,list,idx);
LAB_000189da:
      line = FormatHandle(dated,(int)((ulong)pcVar4 >> 0x10),(int)pcVar4,pcVar3);
      break;
    case 7:
    case 8:
    case 0x18:
    case 0x19:
    case 0x24:
      line = dated;
      break;
    case 9:
      gNameListSel = gNameListSel + 3 & 3;
      FormatCaptainName((uint)gVillains[e->param >> 6].id,word);
      line = FormatHandle(dated,(int)((ulong)word >> 0x10),(int)word,
                          (ulong)(e->param & 0x3f) * 0x1c + 0x39be0);
      gNameListSel = gNameListSel + 1 & 3;
      break;
    case 10:
      bVar1 = e->param;
      list = CSTL_NATION_NAMES;
      goto LAB_00018ac2;
    case 0x10:
    case 0x11:
    case 0x12:
      pcVar3 = FormatIndString(name,CSTL_NATION_NAMES,(uint)(e->param >> 2));
      goto LAB_00018aee;
    case 0x13:
      pcVar3 = gCityData.cities[e->param >> 2].name;
LAB_00018aee:
      idx = e->param & 3;
      list = CSTL_NATION_NAMES;
      goto LAB_000189cc;
    case 0x16:
      pcVar3 = FormatIndString(word,CSTL_NATION_NAMES,e->param & 3);
      pcVar4 = gCityData.cities[e->param >> 2].name;
      goto LAB_000189da;
    case 0x1a:
      bVar1 = e->param;
      list = CSTL_RELATIVES;
LAB_00018ac2:
      pcVar3 = FormatIndString(word,list,(uint)bVar1);
LAB_0001898c:
      line = FormatHandle(dated,pcVar3);
      break;
    default:
      goto switchD_00018958_caseD_1b;
    case 0x1e:
    case 0x22:
      line = FormatHandle(dated,(int)((int)(char)e->type & 0xc0U) >> 1 |
                                (int)((int)(char)e->param & 0xc0U) >> 3 | 0x80,
                          (ulong)(e->param & 0x3f) * 0x1c + 0x39be0);
    }
    AppendHandleToString(text,line);
    shown = shown + 1;
    DisposeHandle(line);
    if (line != dated) {
switchD_00018958_caseD_1b:
      DisposeHandle(dated);
    }
LAB_000188de:
    i = i + 1;
    e = e + 1;
  } while( true );
}


// ===== AddLogEntry @ 00018c46

/* Appends an entry to the log; a full log drops its oldest 32 entries.
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void AddLogEntry(LogType type,short param)

{
  long idx;
  
  if (0x3f < gLogCount) {
    BlockMove(gLog + 0x20,gLog,0x80);
    gLogCount = gLogCount + -0x20;
  }
  idx = (long)gLogCount;
  gLog[idx].day = gDay + gYearsInEra * 0x168;
  gLog[idx].type = (LogType8)type;
  gLog[idx].param = (byte)param;
  gLogCount = gLogCount + 1;
  return;
}


// ===== ShowTreasureFleet @ 00018cba

/* Where the treasure fleet is bound (CStr 65).
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void ShowTreasureFleet(void)

{
  char *place;
  Handle h;
  char endName [16];
  char fmt [64];
  Handle text;
  
  FormatIndString(fmt,CSTL_TREASURE_LOCATION,0);
  if (gTreasureFleetTown == 0xff) {
    place = FormatIndString(endName,CSTL_TREASURE_LOCATION,1);
  }
  else {
    place = gCityData.cities[(int)(uint)gTreasureFleetTown].name;
  }
  h = GetCStr(CSTR_TREASURE_FLEET);
  h = FormatCString(fmt,(int)((ulong)h >> 0x10),(int)h,place);
  HLock(h);
  ShowTextWindow(8,80,*h);
  DisposeHandle(h);
  WaitClickToContinue(96,176);
  return;
}


// ===== ShowSilverTrain @ 00018d70

/* Where the silver train is bound (CStr 64).
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void ShowSilverTrain(void)

{
  char *place;
  Handle h;
  char endName [16];
  char fmt [64];
  Handle text;
  
  FormatIndString(fmt,CSTL_TREASURE_LOCATION,0);
  if (gSilverTrainTown == 0xff) {
    place = FormatIndString(endName,CSTL_TREASURE_LOCATION,2);
  }
  else {
    place = gCityData.cities[(int)(uint)gSilverTrainTown].name;
  }
  h = GetCStr(CSTR_SILVER_TRAIN);
  h = FormatCString(fmt,(int)((ulong)h >> 0x10),(int)h,place);
  HLock(h);
  ShowTextWindow(8,104,*h);
  DisposeHandle(h);
  WaitClickToContinue(96,176);
  return;
}


// ===== ApplyRepChange @ 00018e26

/* Changes the reputation with the current town's nation by delta, and with
   the others by delta times their relation to it; crossing the line between
   1 and 2 stops at the line.
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void ApplyRepChange(short delta)

{
  int iVar1;
  NationW NVar2;
  
  gReputation[(int)gCityNation] = (char)delta + gReputation[(int)gCityNation];
  for (NVar2 = NATION_SPAIN; (int)NVar2 < 4; NVar2 = NVar2 + NATION_ENGLAND) {
    if (NVar2 != gCityNation) {
      iVar1 = (int)gReputation[(int)NVar2] +
              delta * (char)gNationMatrix[(int)gCityNation][(int)NVar2];
      if ((iVar1 < 2) || ('\x01' < gReputation[(int)NVar2])) {
        if ((iVar1 < 2) && ('\x01' < gReputation[(int)NVar2])) {
          iVar1 = 2;
        }
      }
      else {
        iVar1 = 1;
      }
      gReputation[(int)NVar2] = (schar)iVar1;
    }
  }
  return;
}


// ===== InquireAboutVillains @ 00018ecc

/* Asks about the villains seen in town (source: CSt#28 informant).  A menu
   of the villains whose trail holds the town; each pick tells where that
   villain went ("left for" / "is now in") and logs it.  Returns 1 if the
   menu was shown.
   [source: career.c]
   ---- analysis note:
   source = CSt#28 informant: 0 sacked town, 1 tavern, 2 information seller, 3 captured crew.
   Menu (CStr 0x117) of the villains whose town or trail holds town; for each pick: current town ->
   CStr 0x8F
   'is now in %s', else CStr 0x8E 'left for %s' with the next newer trail entry; sets bit 7 on that
   entry (for 'is now in' that is villain.town itself, which MoveVillains 0x1235C takes unmasked as
   its default best town while 0x1250E compares town & 0x3F: a month without a candidate becomes a
   'move' to the same town) and logs event 9 (town | villain << 6). Returns 1 if the menu was shown.
   source is reused for the
   CStr id. Names via gNameListSel - 1 while it runs. */

short InquireAboutVillains(short source,short town)

{
  char *pcVar1;
  Handle format;
  short choice;
  long villainOfs;
  uint logParam;
  int count;
  int unaff_D6w;
  int v;
  int slot;
  int aiStackY_1000c [32713];
  undefined2 uVar2;
  undefined2 uVar3;
  Handle ppcVar4;
  uint nextTown;
  char buf [64];
  Handle names;
  Handle menuText;
  int matches [4];
  
  gNameListSel = gNameListSel + 3 & 3;
  count = 0;
  for (v = 0; v < 4; v = v + 1) {
    if (gVillains[v].nationPlus1 != 0) {
      for (unaff_D6w = -1; unaff_D6w < 4; unaff_D6w = unaff_D6w + 1) {
        if ((gVillains[v].trail[unaff_D6w] & 0x3f) == town) break;
      }
      if (unaff_D6w < 4) {
        matches[count] = v;
        count = count + 1;
      }
    }
  }
  if (count == 0) {
    choice = 0;
  }
  else {
    names = NewHandle(0);
    for (v = 0; v < count; v = v + 1) {
      FormatCaptainName((uint)gVillains[matches[v]].id,buf);
      AppendCStringToHandle(names,s__000374b9);
      AppendCStringToHandle(names,buf);
      AppendCStringToHandle(names,s___000374bc);
    }
    villainOfs = (long)town * 0x1c + 0x39be0;
    ppcVar4 = names;
    pcVar1 = FormatIndString(buf,CSTL_INFORMANT_GROUPS,source);
    uVar2 = (undefined2)((ulong)pcVar1 >> 0x10);
    uVar3 = SUB42(pcVar1,0);
    format = GetCStr(CSTR_QUITE_FAMILIAR_RECENT_COMINGS);
    menuText = FormatHandle(format,uVar2,uVar3,(int)((ulong)villainOfs >> 0x10),(int)villainOfs,
                            ppcVar4);
    DisposeHandle(names);
    MaybeMoveHHi(menuText);
    HLock(menuText);
    do {
      choice = ShowTextMenu(80,72,*menuText);
      if (choice == count) break;
      v = matches[choice];
      villainOfs = (long)v * 8;
      for (slot = 3; -2 < slot; slot = slot + -1) {
        if ((*(byte *)(villainOfs + 0x3afaa + (long)slot) & 0x3f) == town) {
          nextTown = *(byte *)(villainOfs + 0x3afa9 + (long)slot) & 0x3f;
          unaff_D6w = slot;
        }
      }
      *(char *)(villainOfs + 0x3afaa + (long)unaff_D6w) = (char)town + -0x80;
      if (unaff_D6w < 0) {
        source = 0x8f;
        logParam = town;
      }
      else {
        source = 0x8e;
        logParam = nextTown;
      }
      logParam = logParam + (int)(villainOfs / 8) * 0x40;
      AddLogEntry(LOG_VILLAIN,logParam);
      ShowCStrWindowFormatted
                ((matches[choice] + 2) * 8,(14 - matches[choice]) * 8,source,(uint)gVillains[v].id,
                 (long)(int)(logParam & 0x3f) * 0x1c + 0x39be0);
      WaitClickToContinue(96,176);
    } while (count != 1);
    DisposeHandle(menuText);
    choice = 1;
  }
  gNameListSel = gNameListSel + 1 & 3;
  return choice;
}


// ===== ResetParty @ 0001919e

/* A fresh start after prison or a new expedition: one ship of the old
   flagship's class, 15 tons of food, crew 16 + fame.  gold10 == 0 takes a
   tenth of the personal share.
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void ResetParty(ushort gold10)

{
  Ship SVar1;
  
  if (gold10 == 0) {
    gPersonalGold10 = gPersonalGold10 - gPersonalGold10 / 10;
    gold10 = gPersonalGold10;
  }
  gParty.gold10 = gold10 / 10;
  SVar1 = (Ship)((byte)gParty.ships[0] & 7);
  INSERT(0,0,4,4);
  INSERT(gParty.ships[0],SVar1.type,0,4);
  gParty.fleetPoints = (char)SVar1 * '\x02' + 2;
  gParty.cannon = (char)SVar1 * '\x02' + 6;
  gParty.cargo2Tons = 0;
  gParty.goodsTons = 0;
  gParty.foodTons = 0xf;
  gParty.foodFrac = 0;
  gParty.shipCount = 1;
  gParty.crew = (int)gFame + 0x10;
  if (gParty.crew == 0) {
    gParty.crew = 1;
  }
  gDiscontent = 0;
  gVisitFlags = VF_NONE;
  return;
}


// ===== CrewLeaves @ 00019258

/* count men leave (at least one stays) and take their share of the gold.
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void CrewLeaves(ushort count)

{
  ulong num;
  ulong uVar1;
  
  if (gParty.crew <= count) {
    count = gParty.crew - 1;
  }
  uVar1 = (ulong)gParty.crew;
  num = vrmul((long)(int)count,(ulong)gParty.gold10);
  uVar1 = vrdiv(num,uVar1);
  gParty.gold10 = gParty.gold10 - (int)uVar1;
  gParty.crew = gParty.crew - count;
  return;
}


// ===== AddTreasureMapPiece @ 000192b8

/* Adds a map piece: site 0 pirate treasure (5 pieces), 1 lost relative,
   2 Inca treasure (4 pieces).  An empty site first gets a random place
   from 'Data' 2 whose nearest town is neither the current town nor any
   site's town.  Then ShowTreasureMap(site).
   BUG (original): a complete site 0 ors in an uninitialised piece.
   [source: career.c]
   ---- analysis note:
   site 0 pirate treasure (5 pieces), 1 lost relative, 2 Inca treasure (4 pieces). Creates the site
   if empty: a random
   'Data' 2 point whose nearest town is not the current town nor any site's town. Adds one random
   missing piece;
   site 0 on difficulty 0 and sites 1/2 with 4 pieces become 0x1F (complete). Then
   ShowTreasureMap(site).
   BUG (latent): site 0 already complete -> pieces |= uninitialised D6. */

void AddTreasureMapPiece(HiddenSiteId site)

{
  long lVar1;
  HiddenSitePointsResource **res;
  ulong uVar2;
  uint town;
  byte unaff_D6b;
  bool complete;
  byte have;
  uint piece;
  int pointOfs;
  HiddenSite *rec;
  
  lVar1 = (long)(int)site;
  rec = gHiddenSites + lVar1;
  if (rec->pieces == 0) {
    res = (HiddenSitePointsResource **)GetResource(RT_DATA,DATA_HIDDEN_SITE_POINTS);
    if (*res == (HiddenSitePointsResource *)0x0) {
      LoadResource((Handle)res);
    }
    do {
      do {
        uVar2 = Random();
        pointOfs = (int)((uVar2 & 0xffff) % 0x70) * 2;
        gHiddenSites[lVar1].x = (&(*res)->points[0].x)[pointOfs];
        gHiddenSites[lVar1].y = (&(*res)->points[0].x)[pointOfs + 1];
        town = NearestTown((uint)gHiddenSites[lVar1].x,(uint)gHiddenSites[lVar1].y,gTownCount);
      } while (gCurrentCityIndex == town);
    } while (((gHiddenSites[0].town == town) || (gHiddenSites[1].town == town)) ||
            (gHiddenSites[2].town == town));
    gHiddenSites[lVar1].town = (byte)town;
  }
  have = gHiddenSites[0].pieces;
  if (site == SITE_TREASURE) {
    town = (uint)gHiddenSites[0].pieces;
                    /* BUG: all 5 pieces -> skips the loop, D6 (never set here) is ORed into pieces
                        */
    if ((town & 0x1f) != 0x1f) {
      do {
        uVar2 = Random();
        piece = 0x10 >> (uVar2 & 0xffff) % 5;
        unaff_D6b = (byte)piece;
      } while ((piece & town) != 0);
    }
    gHiddenSites[0].pieces = unaff_D6b | have;
    complete = gDifficulty == DIFFICULTY_APPRENTICE;
  }
  else {
    have = rec->pieces;
    if ((have & 0xf) != 0xf) {
      do {
        lVar1 = Random();
        town = 8 >> ((uint)lVar1 & 3);
      } while ((town & have) != 0);
      rec->pieces = (byte)town | have;
    }
    complete = (rec->pieces & 0xf) == 0xf;
  }
  if (complete) {
    rec->pieces = 0x1f;
  }
  ShowTreasureMap(site);
  return;
}


// ===== CheckCareerOver @ 0001942c

/* Ends the career (longjmp 255) at the end of a famous expedition, or when
   the captain is too old and ill.
   [source: career.c]
   ---- analysis note:
   Named: CStr 0x11c (crew squanders the gold) / 0x11d (too old and ill) then longjmp 0xff to end
   the career */

void CheckCareerOver(void)

{
  short sVar1;
  
  gCareerEndInPort = gPartyLocation & LOC_IN_PORT;
  if ((gGameFlags & GF_FAMOUS_EXPEDITION) != GF_NONE) {
    ShowCStrWindow(24,104,CSTR_CREW_RUSHES_OFF_SQUANDER);
    WaitClickToContinue(96,176);
    longjmp(gCareerJmpBuf,0xff);
  }
  sVar1 = HealthLevel();
  if (sVar1 == 3) {
    ShowCStrWindow(24,104,CSTR_CREW_SCATTERS_WINDS_ADVANCING);
    WaitClickToContinue(96,176);
    longjmp(gCareerJmpBuf,0xff);
  }
  return;
}


// ===== RemoveShip @ 000194c8

/* Removes ship index.  The last ship: the captain is put ashore next to
   the town (inPort) or cast away on an island, then imprisoned.
   Otherwise, unless keepCargo, the ship's share of gold and cargo is lost.
   [source: career.c]
   ---- analysis note:
   Removes gParty.ships[index]. The last ship: castaway (inPort 0: PlaceCastawayOnIsland) or put
   ashore
   next to the town, then Imprisoned. Otherwise keepCargo 0 loses the ship's share (its fleet points
   / the fleet's)
   of gold and cargo.
   Game rules, see analysis/game_rules.md */

short RemoveShip(short index,short keepCargo,short inPort)

{
  char *pcVar1;
  uint uVar2;
  double dVar3;
  undefined2 uVar4;
  CStrId cstrId;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar8;
  double *pdVar7;
  char word [64];
  double share;
  ushort food;
  ushort shipPoints;
  
  if (gParty.shipCount == 1) {
    ClearScreen();
    if (inPort == 0) {
      DrawPicture(24,72,ANIM_CAST);
      ShowCStrWindow(8,8,CSTR_LAST_SHIP_GONE_WASHED);
      PlaceCastawayOnIsland();
    }
    else {
      DrawPicture(16,64,ANIM_PRISON);
      ShowCStrWindowFormatted
                (8,8,CSTR_MEN_FLEE_PANIC_TIDE,(int)((ulong)gCurrentCity->name >> 0x10),
                 (int)gCurrentCity->name);
      PlacePartyNextToTown(gCurrentCity);
    }
    gVoyageResume = RESUME_NEW;
    Imprisoned();
    pcVar1 = FormatIndString(word,CSTL_DIFFICULTY_ARTICLE,(uint)gDifficulty);
    if (inPort == 0) {
      cstrId = CSTR_ONE_DAY_SMALL_SHIP;
    }
    else {
      cstrId = CSTR_FORMER_COMRADES_TAKE_PITY;
    }
    ShowCStrWindowFormatted(8,120,cstrId,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1);
    keepCargo = WaitClickToContinue(96,176);
  }
  else {
    shipPoints = gParty.ships[index].type * 2 + 2;
    dVar3 = ducvt((uint)gParty.fleetPoints);
    uVar4 = (undefined2)((ulonglong)dVar3 >> 0x30);
    uVar5 = (undefined2)((ulonglong)dVar3 >> 0x20);
    uVar6 = (undefined2)((ulonglong)dVar3 >> 0x10);
    uVar8 = SUB82(dVar3,0);
    dVar3 = ducvt(shipPoints);
    share = drdiv(dVar3,(double)CONCAT62(CONCAT42(CONCAT22(uVar4,uVar5),uVar6),uVar8));
    gParty.fleetPoints = gParty.fleetPoints - (char)shipPoints;
    for (; index < 8; index = index + 1) {
      gParty.ships[index] = gParty.ships[(long)index + 1];
    }
    gParty.shipCount = gParty.shipCount - 1;
    if (keepCargo == 0) {
      pdVar7 = &share;
      dVar3 = ducvt(gParty.gold10);
      dVar3 = dlmul(dVar3,pdVar7);
      uVar2 = udcvt(dVar3);
      gParty.gold10 = gParty.gold10 - uVar2;
      food = CONCAT11(gParty.foodTons,gParty.foodFrac);
      uVar4 = 3;
      uVar5 = 0x1db0;
      pdVar7 = &share;
      dVar3 = ducvt(food);
      dVar3 = dlmul(dVar3,pdVar7);
      dVar3 = dladd(dVar3,(double *)CONCAT22(uVar4,uVar5));
      uVar2 = udcvt(dVar3);
      food = food - uVar2;
      gParty.foodTons = (byte)(food >> 8);
      gParty.foodFrac = (byte)food;
      uVar4 = 3;
      uVar5 = 0x1db0;
      pdVar7 = &share;
      dVar3 = ducvt((uint)gParty.goodsTons);
      dVar3 = dlmul(dVar3,pdVar7);
      dVar3 = dladd(dVar3,(double *)CONCAT22(uVar4,uVar5));
      uVar2 = udcvt(dVar3);
      gParty.goodsTons = gParty.goodsTons - (char)uVar2;
      uVar4 = 3;
      uVar5 = 0x1db0;
      pdVar7 = &share;
      dVar3 = ducvt((uint)gParty.cargo2Tons);
      dVar3 = dlmul(dVar3,pdVar7);
      dVar3 = dladd(dVar3,(double *)CONCAT22(uVar4,uVar5));
      uVar2 = udcvt(dVar3);
      gParty.cargo2Tons = gParty.cargo2Tons - (char)uVar2;
      pdVar7 = &share;
      dVar3 = ducvt((uint)gParty.cannon);
      dVar3 = dlmul(dVar3,pdVar7);
      uVar2 = udcvt(dVar3);
      keepCargo = uVar2 & 0xff;
      gParty.cannon = gParty.cannon - (char)uVar2;
    }
  }
  return keepCargo;
}


// ===== CheckCrewAndHold @ 000197c6

/* Too few men for the ships: the player picks a ship to abandon.  Too
   much cargo for the hold: the trade screen throws some overboard.
   Repeats until both fit.
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short CheckCrewAndHold(void)

{
  short cursorLevel;
  Handle items;
  short index;
  int iVar1;
  short keepCargo;
  short inPort;
  short prices [5];
  ushort amounts [5];
  short freeTons;
  
  cursorLevel = GetCursorLevel();
  do {
    if (gParty.crew < (uint)gParty.shipCount * 8) {
      if (cursorLevel < 0) {
        ShowCursor();
      }
      if (gParty.shipCount == 1) {
        gWrapWidth = 192;
        ShowCStrWindow(48,48,CSTR_DO_NOT_ENOUGH_CREWMEN);
        WaitClickToContinue(96,176);
        RemoveShip(0,0,(uint)((gPartyLocation & LOC_IN_PORT) != LOC_AT_SEA));
      }
      else {
        items = BuildShipListText(&gParty,CSTR_CREW_TOO_SMALL_MAN);
        inPort = 0;
        keepCargo = 1;
        index = ShowMenuHandle(32,48,items);
        RemoveShip(index,keepCargo,inPort);
        DisposeHandle(items);
      }
    }
    else {
      iVar1 = (uint)gParty.fleetPoints * 10 -
              ((uint)gParty.cargo2Tons +
              (uint)gParty.goodsTons + (uint)gParty.foodTons + (uint)(gParty.cannon >> 1));
      if (-1 < iVar1) {
        return iVar1;
      }
      ClearScreen();
      ShowCStrWindow(16,160,CSTR_MORE_CARGO_THAN_WILL);
      for (iVar1 = 0; iVar1 < 5; iVar1 = iVar1 + 1) {
        prices[iVar1] = 0;
        amounts[iVar1] = 0;
      }
      if (cursorLevel < 0) {
        ShowCursor();
      }
      TradeScreen(TRADE_OVERBOARD,amounts,prices);
    }
    if (cursorLevel < 0) {
      HideCursor();
    }
  } while( true );
}


// ===== Imprisoned @ 0001995a

/* Prison: months pass (fame / 2 + 6 times 27 days), then the party starts
   again with nothing; the mission and the prisoners are lost, and the
   difficulty drops a level.
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void Imprisoned(void)

{
  short sVar1;
  int i;
  CaptainId *pCVar2;
  EventRecord EStack_14;
  
  CheckCareerOver();
  gDiscontent = 0xf0;
  for (i = 0; i <= (int)gFame / 2 + 6; i = i + 1) {
    GetNextEventHotkeys(-1,&EStack_14);
    AdvanceDays(0x1b,176,80);
  }
  ResetParty(0);
  gMission.type = MISSION_NONE;
  for (i = 0; i < 8; i = i + 1) {
    pCVar2 = gPrisoners + i;
    pCVar2->rank = 0;
    pCVar2->pirate = 0;
    pCVar2->nation = 0;
    pCVar2->name = 0;
  }
  sVar1 = HealthLevel();
  ShowCStrWindow(32,64,sVar1 + CSTR_MONTHS_PASS_QUICKLY_SEARCH);
  WaitClickToContinue(96,176);
  gDifficulty = gDifficulty - ((gDifficulty & DIFFICULTY_SWASHBUCKLER) != DIFFICULTY_APPRENTICE);
  return;
}


// ===== MissionReached @ 00019a22

/* The mission's target is reached: tells it, logs it, marks it done (negative).
   [source: career.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void MissionReached(void)

{
  uint param;
  LogType type;
  
  gWrapWidth = 240;
  ShowCStrWindowFormatted
            (64,32,(char)gMission.type + 0x14a,gCityData.cities[(int)(char)gMission.fromTown].name,
             (int)(char)gMission.pirate);
  WaitClickToContinue(96,176);
  if (gMission.type == MISSION_PIRATE) {
    param = (int)(char)gMission.targetTown & 0x3fU | ((int)(char)gMission.pirate & 0x18U) << 3;
    type = (int)(char)gMission.nation << 6 | LOG_PIRATE_CAUGHT;
  }
  else {
    param = (uint)(char)gMission.targetTown;
    type = (int)(char)gMission.type + LOG_ACCEPT_RESCUE;
  }
  AddLogEntry(type,param);
  gMission.type = -gMission.type;
  return;
}


// ===== main @ 00019af6

/* Checks the loader's vectors and the CRC of the protection code
   (CRC16 of 0x1F37A, protect_code_words - 8 words, must be 0xC613), then
   runs careers: the title menu first and whenever Retire() returns
   RETIRE_NEW_GAME, until it returns RETIRE_QUIT. Then back to the desktop.
   [source: main.c]
   ---- analysis note:
   C main, called by _start. VerifyLoaderVectors_A, then the tamper check
   CRC16_Args(DiskProtectionCheck,
   267 words, init 0x1234, poly 0x4321) must be 0xC613 or Pterm(2). InitSystem, then loop: TitleMenu
   (first pass
   and whenever Retire returned < 0), PlayCareer, Retire; ends when Retire returns >= 1, then
   QuitToDesktop. */

int main(int argc,char **argv,char **envp)

{
  ushort crc;
  long lVar1;
  int extraout_D0w;
  RetireResult retireResult;
  
  retireResult = RETIRE_NEW_GAME;
  VerifyLoaderVectors_A();
                    /* Tamper check: CRC16(0x1f37a, 267 words, init 0x1234, poly 0x4321) must be
                       0xC613, else Pterm(2). */
  crc = CRC16_Args((ushort *)DiskProtectionCheck,protect_code_words - 8,0x1234,0x4321);
  if (crc != 0xc613) {
                    /* WARNING: Subroutine does not return */
    Pterm(2);
  }
  InitSystem();
  do {
    if ((int)retireResult < 0) {
      TitleMenu();
    }
    PlayCareer();
    lVar1 = Retire();
    retireResult = (RetireResult)lVar1;
  } while ((int)retireResult < 1);
  QuitToDesktop();
  return extraout_D0w;
}


// ===== SelectTileTable @ 00019b72

/* Selects the palette for a picture: the treasure palette for id 1002.
   [source: mapview.c]
   ---- analysis note:
   gTileTable = id == 0x3EA ? gTileTableTreasure : gTileTableMap. */

void SelectTileTable(short id)

{
  byte *pbVar1;
  
  if (id == 0x3ea) {
    pbVar1 = gTileTableTreasure;
  }
  else {
    pbVar1 = gTileTableMap;
  }
  gTileTable = pbVar1;
  return;
}


// ===== DrawScreenTiles @ 00019b96

/* Draws gScreenTiles (25 x 40).  pieces == -1: the normal map, straight on
   the screen.  Otherwise a treasure map, drawn offscreen with a random
   border; the quadrants whose bit 0..3 in pieces is clear are blanked and
   labelled with string list 140 entry 3, then the picture is copied.
   [source: mapview.c]
   ---- analysis note:
   Draws gScreenTiles (25 x 40). pieces 0xFFFF: the normal map, on the screen. Else a treasure map,
   offscreen with random border tiles; quadrants whose bit 0..3 is clear are blanked with
   CSt#0x8C[3]; then copied. */

void DrawScreenTiles(ushort pieces)

{
  BitMap *pBVar1;
  Ptr screen;
  int iVar2;
  short titleWidth;
  ulong uVar3;
  int iVar4;
  BitMap **h;
  MapTile (*tiles) [40];
  char title [32];
  GrafPort *savedPort;
  GrafPort port;
  Rect quadRect;
  
  iVar2 = 0;
  tiles = gScreenTiles;
  gAnimsRunning = false;
  h = (BitMap **)0x0;
  if (pieces != 0xffff) {
    h = gSpriteOffscreen;
  }
  if (h != (BitMap **)0x0) {
    HLock((Handle)h);
    savedPort = gThePort;
    OpenPort(&port);
    SetPortBits(*h);
    pBVar1 = *h;
    port.portRect.right = (pBVar1->bounds).right;
    port.portRect.bottom = (pBVar1->bounds).bottom;
    port.portRect.left = (pBVar1->bounds).left;
    port.portRect.top = (pBVar1->bounds).top;
    gThePort->fgColor = COLOR_BLACK;
    gThePort->bkColor = COLOR_WHITE;
    gThePort->mode = MODE_NORMAL;
  }
  HideCursor();
  EraseSprites();
  Setpalette(gTileTable);
  screen = (gThePort->portBits).baseAddr;
  for (iVar4 = 0; iVar4 < 0x19; iVar4 = iVar4 + 1) {
    DrawTileString((char *)tiles,screen,0,iVar2,0x28,0);
    iVar2 = iVar2 + 8;
    tiles = tiles + 1;
  }
  if (h != (BitMap **)0x0) {
    gThePort->fgColor = COLOR_WHITE;
    DrawHorizontalBorderTiles(screen);
    DrawVerticalBorderTiles(screen);
    FormatIndString(title,CSTL_TREASURE_MAP_TITLES,TITLE_MISSING);
    iVar2 = strlen(title);
    titleWidth = TextWidth(title,0,iVar2);
    uVar3 = 0;
    while (iVar4 = (int)uVar3, iVar4 < 4) {
      if ((pieces & 1 << (uVar3 & 0x3f)) == 0) {
        DrawBorderQuadrant(iVar4,screen);
        if ((uVar3 & 1) == 0) {
          quadRect.left = 0;
        }
        else {
          quadRect.left = 176;
        }
        if ((uVar3 & 2) == 0) {
          quadRect.top = 0;
        }
        else {
          quadRect.top = 112;
        }
        quadRect.right = quadRect.left + 143;
        quadRect.bottom = quadRect.top + 87;
        FillRectColor(&quadRect,COLOR_BLACK);
        MoveTo(((quadRect.left + quadRect.right) - titleWidth) / 2,
               (quadRect.top + quadRect.bottom + 8) / 2);
        DrawText(gThePort,title,iVar2);
      }
      uVar3 = (ulong)(iVar4 + 1);
    }
    gThePort = savedPort;
    ClosePort();
    CopyScreen(screen,(gThePort->portBits).baseAddr);
    HUnlock((Handle)h);
  }
  CopyScreenToOffscreen();
  ShowCursor();
  return;
}


// ===== BuildMapView @ 00019dc8

/* BuildMapView(x * 64, y * 32): fills gScreenTiles (40 x 25 tile chars)
   from a 10 x 13 point window of the terrain, 4 x 2 tiles per point.
   [source: mapview.c]
   ---- analysis note:
   BuildMapView(x*64, y*32): fills gScreenTiles (40x25 tile chars) from a 10x13-point
   window of the terrain, 4x2 tiles per point (DrawMapCell). */

void BuildMapView(ushort x64,ushort y32)

{
  uint uVar1;
  ushort y;
  ushort uVar2;
  Terrain TVar3;
  uint x;
  int iVar4;
  int iVar5;
  
  uVar1 = x64 >> 6;
  y = y32 >> 5;
  if (y == 0) {
    uVar2 = 0;
  }
  else {
    uVar2 = y - 1;
  }
  x = uVar1;
  for (iVar4 = 0; iVar4 < 10; iVar4 = iVar4 + 1) {
    TVar3 = GetTerrain(x,uVar2);
    gCoastAbove[(int)(x & 0xf)] =
         gTerrainTileBase[(int)TVar3] & COAST_EDGE_IF_WATER ^ COAST_EDGE_IF_WATER;
    x = x + 1;
  }
  for (iVar4 = 0; iVar4 < 0xd; iVar4 = iVar4 + 1) {
    TVar3 = GetTerrain(uVar1 - 1,y);
    gCoastLeft = (int)(char)gTerrainTileBase[(int)TVar3] & COAST_EDGE_IF_WATER ^ COAST_EDGE_IF_WATER
    ;
    uVar2 = uVar1;
    for (iVar5 = 0; iVar5 < 10; iVar5 = iVar5 + 1) {
      DrawMapCell(iVar4 << 1,iVar5 << 2,uVar2,y);
      uVar2 = uVar2 + 1;
    }
    y = y + 1;
  }
  return;
}


// ===== DrawMapCell @ 00019ea6

/* One terrain point -> 4 x 2 tile chars at (row, col): TILE_TOWN_0 | base +
   rand() % 4, seeded from the position so the map always looks the same; coast
   tiles where water meets land: ^ 0x30 gives the TILE_..._TOP tiles (0x60..) in
   the top row, | 0x30 the TILE_..._LEFT tiles (0x70..) in the left column.
   [source: mapview.c]
   ---- analysis note:
   One terrain point -> 4x2 tile chars: 'P' | gTerrainTileBase[t] + rand()%4 with
   srand((2x+1)*0x3001 + (2y+1)*0x4200); coast edge tiles (^0x30 top row, |0x31 left column) where
   water and non-water meet. */

void DrawMapCell(short row,short col,ushort x,ushort y)

{
  Terrain terrain;
  long rowOfs;
  int iVar1;
  long tileCol;
  long tileRow;
  ushort tile;
  CoastEdgeW waterEdge;
  
  terrain = GetTerrain(x,y);
  tile = (int)(char)gTerrainTileBase[(int)terrain] | 0x50;
  waterEdge = (int)(char)gTerrainTileBase[(int)terrain] & COAST_EDGE_IF_WATER;
  if (waterEdge == (int)(char)gCoastAbove[(int)(x & 0xf)]) {
    tile = tile ^ 0x30;
  }
  gCoastAbove[(int)(x & 0xf)] = (CoastEdge)waterEdge ^ COAST_EDGE_IF_WATER;
  srand((x * 2 + 1) * 0x3001 + (y * 2 + 1) * 0x4200);
  for (tileRow = 0; tileRow < 2; tileRow = tileRow + 1) {
    rowOfs = lrmul(tileRow + row,0x28);
    for (tileCol = 3; -1 < tileCol; tileCol = tileCol + -1) {
      iVar1 = rand();
      (gScreenTiles[0] + col + rowOfs)[tileCol] = (MapTile)tile + (char)((long)iVar1 % 4);
    }
    if (waterEdge == gCoastLeft) {
      gScreenTiles[0][col + rowOfs] = (MapTile)tile | (tile & 0x10) != 0 | 0x30;
    }
    tile = tile & 0xf | 0x50;
  }
  gCoastLeft = waterEdge ^ COAST_EDGE_IF_WATER;
  return;
}


// ===== GetTerrain @ 00019fe8

/* GetTerrain(x 0..159, y 0..199): 0 town, 1 shoals, 2 land, 3 sea.
   Each map block holds 4 x 8 points, 2 bits per point.
   [source: mapview.c]
   ---- analysis note:
   GetTerrain(x 0..159, y 0..199): 0 town, 1 shoals, 2 land, 3 sea.
   (gMapBlocks[gMapBlockGrid[(y>>3)*40 + (x>>2)]*8 + (y&7)] >> (6-2*(x&3))) & 3 */

Terrain GetTerrain(ushort x,ushort y)

{
  return gMapBlocks[0][(uint)gMapBlockGrid[0][(y >> 3) * 0x28 + (x >> 2)] * 8 + (y & 7)] >>
         ((x & 0x3) * -2 + 6 & 0x3f) & TERRAIN_SEA;
}


// ===== DrawHorizontalBorderTiles @ 0001a05a

/* Random border tiles along the top and bottom rows of a treasure map.
   [source: mapview.c]
   ---- analysis note:
   Random border tiles along the top (0x84 + rnd 5) and bottom (0x89 +) rows; corners 0x80..0x83. */

void DrawHorizontalBorderTiles(void *screen)

{
  int iVar1;
  int i;
  char bottomRow [40];
  char topRow [40];
  
  topRow[0] = -0x80;
  topRow[0x27] = -0x7f;
  bottomRow[0] = -0x7e;
  bottomRow[0x27] = -0x7d;
  for (i = 1; i < 0x27; i = i + 1) {
    iVar1 = rand();
    topRow[i] = (char)((long)iVar1 % 5) + -0x7c;
    iVar1 = rand();
    bottomRow[i] = (char)((long)iVar1 % 5) + -0x77;
  }
  DrawTileString(topRow,screen,0,0,0x28,1);
  DrawTileString(bottomRow,screen,0,192,0x28,1);
  return;
}


// ===== DrawVerticalBorderTiles @ 0001a0f4

/* Random border tiles down the left and right edges of a treasure map.
   [source: mapview.c]
   ---- analysis note:
   Random border tiles down the left (0x8E + rnd 5) and right (0x93 +) edges. */

void DrawVerticalBorderTiles(void *screen)

{
  int iVar1;
  int y;
  int row;
  char tile [2];
  
  y = 8;
  for (row = 1; row < 0x18; row = row + 1) {
    iVar1 = rand();
    tile[0] = (char)((long)iVar1 % 5) + -0x72;
    DrawTileString(tile,screen,0,y,1,1);
    iVar1 = rand();
    tile[0] = (char)((long)iVar1 % 5) + -0x6d;
    DrawTileString(tile,screen,312,y,1,1);
    y = y + 8;
  }
  return;
}


// ===== DrawBorderQuadrant @ 0001a17e

/* The inner border of one quadrant of a treasure map (bit 0: right half,
   bit 1: bottom half), drawn where a missing piece meets the map.
   [source: mapview.c]
   ---- analysis note:
   Inner border of one quadrant (bit 0 right half, bit 1 bottom half) of a treasure map. */

void DrawBorderQuadrant(short quadrant,void *screen)

{
  ulong uVar1;
  char rowTile;
  int y;
  short x;
  int i;
  char sideTile;
  short rowY;
  short rowX;
  char oneTile [2];
  char rowTiles [18];
  
  if ((quadrant & 1U) == 0) {
    sideTile = -0x72;
    rowX = 0;
    x = 144;
  }
  else {
    sideTile = -0x6d;
    rowX = 0xb0;
    x = 168;
  }
  if ((quadrant & 2U) == 0) {
    rowTile = -0x7c;
    rowY = 0x58;
    y = 0;
  }
  else {
    rowTile = -0x77;
    rowY = 0x68;
    y = 112;
  }
  for (i = 0; i < 0x12; i = i + 1) {
    uVar1 = XbiosRandom();
    rowTiles[i] = rowTile + (char)((uVar1 & 0xffff) % 5);
  }
  DrawTileString(rowTiles,screen,rowX,rowY,0x12,1);
  for (i = 0; i < 0xb; i = i + 1) {
    uVar1 = XbiosRandom();
    oneTile[0] = sideTile + (char)((uVar1 & 0xffff) % 5);
    DrawTileString(oneTile,screen,x,y,1,1);
    y = y + 8;
  }
  return;
}


// ===== ShowCStrMenu @ 0001a278

/* ShowMenuHandle(x, y, GetCStr(cstrId)): the chosen line, -1 if no such CStr.
   [source: window.c]
   ---- analysis note:
   ShowMenuHandle(x, y, GetCStr(cstrId)): the chosen line, or -1 if the CStr does not exist. */

short ShowCStrMenu(short x,short y,CStrId cstrId)

{
  Handle items;
  short choice;
  
  choice = -1;
  items = GetCStr(cstrId);
  if (items != (Handle)0x0) {
    choice = ShowMenuHandle(x,y,items);
  }
  return choice;
}


// ===== ShowMenuHandle @ 0001a2b4

/* Locks a text handle and runs ShowTextMenu on it.
   [source: window.c]
   ---- analysis note:
   Named: locks a text handle and runs ShowTextMenu on it */

short ShowMenuHandle(short x,short y,Handle items)

{
  short sVar1;
  
  HLock(items);
  sVar1 = ShowTextMenu(x,y,*items);
  HUnlock(items);
  return sVar1;
}


// ===== ShowTextMenu @ 0001a2f2

/* Draws a text window and lets the player pick one of its choice lines.
   [source: window.c]
   ---- analysis note:
   Named: draws a text window and lets the player pick one of the choice lines (8-pixel rows);
   disabled rows in mask 0x3d798 */

short ShowTextMenu(short x,short y,char *text)

{
  short choice;
  Rect content;
  short firstChoice;
  
  choice = DrawTextWindow(x,y,text,&content,(BitMap *)0x0);
  choice = TrackMenuChoice(choice,&content,1);
  gDisabledChoices = 0;
  return choice;
}


// ===== ShowTextMenuDoubleRows @ 0001a33c

/* The same with 16-pixel rows (each choice is two lines high).
   [source: window.c]
   ---- analysis note:
   DrawTextWindow + TrackMenuChoice(firstChoice, content, 2): a menu with 16-pixel rows;
   gDisabledChoices = 0 afterwards. */

short ShowTextMenuDoubleRows(short x,short y,char *text)

{
  short choice;
  Rect content;
  short firstChoice;
  
  choice = DrawTextWindow(x,y,text,&content,(BitMap *)0x0);
  choice = TrackMenuChoice(choice,&content,2);
  gDisabledChoices = 0;
  return choice;
}


// ===== ShowCStrWindow @ 0001a386

/* ShowTextWindowHandle(x, y, GetCStr(cstrId)) if the CStr exists.
   [source: window.c] */

void ShowCStrWindow(short x,short y,CStrId cstrId)

{
  Handle text;
  
  text = GetCStr(cstrId);
  if (text != (Handle)0x0) {
    ShowTextWindowHandle(x,y,text);
  }
  return;
}


// ===== ShowTextWindow @ 0001a3b4

/* Draws a text window at (x, y) without input.  Returns nothing; callers
   that use the value get DrawTextWindow's first choice line as a signed byte.
   [source: window.c]
   ---- analysis note:
   Draws a text window at (x, y) without input (DrawTextWindow with no background save); returns
   DrawTextWindow's first choice line as a signed byte. */

short ShowTextWindow(short x,short y,char *text)

{
  short sVar1;
  
  sVar1 = DrawTextWindow(x,y,text,(Rect *)0x0,(BitMap *)0x0);
  return (int)(char)sVar1;
}


// ===== ShowTextWindowHandle @ 0001a3d8

/* Locks a text handle and draws it as a text window.
   [source: window.c]
   ---- analysis note:
   Named: locks a text handle and draws it as a text window */

void ShowTextWindowHandle(short x,short y,Handle text)

{
  HLock(text);
  DrawTextWindow(x,y,*text,(Rect *)0x0,(BitMap *)0x0);
  HUnlock(text);
  return;
}


// ===== RandomFrameStyle @ 0001a416

/* A random window frame colour 1..5 (3 is replaced by 1).
   [source: window.c]
   ---- analysis note:
   Random window frame colour 1..5 (3 is replaced by 1). */

short RandomFrameStyle(void)

{
  ulong uVar1;
  int iVar2;
  
  uVar1 = XbiosRandom();
  iVar2 = (int)((uVar1 & 0xffff) % 5) + 1;
  if (iVar2 == 3) {
    iVar2 = 1;
  }
  return iVar2;
}


// ===== DrawTextWindow @ 0001a446

/* Word-wraps text into a box at (x, y); x == -1 centres it.  The box is
   kept inside the 320 x 200 screen.  If saveBits is given, the screen under
   the box is saved into it (in the sprite offscreen).  The box is filled,
   framed in gNextFrameStyle (then reset to -1) and the lines drawn in
   colour 9.  contentRect (optional) gets the box inset by (5, 7).
   Returns the first choice line.
   [source: window.c]
   ---- analysis note:
   Word-wraps text into a box at (x, y) (x = -1 centres; kept inside 320x200). saveBits (optional)
   gets the box's
   bounds and the sprite offscreen and saves the screen under it (SaveScreenBits(&saveBits): a
   one-level handle).
   Fills, frames with gNextFrameStyle (-1: RandomFrameStyle; reset to -1 afterwards), draws the
   lines in colour 9.
   contentRect (optional) = the box inset by (5, 7). Returns the first choice line. */

short DrawTextWindow(short x,short y,char *text,Rect *contentRect,BitMap *saveBits)

{
  short widthThenStyle;
  Rect box;
  short firstChoice;
  int lineCount;
  int bottomEdge;
  
  widthThenStyle = WordWrapText(text,&lineCount,&firstChoice);
  if (x == -1) {
    x = 159 - (widthThenStyle + 20 >> 1);
  }
  box.right = x + widthThenStyle + 20 + -1;
  bottomEdge = y + lineCount * 8 + 0xe;
  box.bottom = bottomEdge + -1;
  if (199 < box.bottom) {
    y = y - (bottomEdge + -200);
    box.bottom = 199;
  }
  if (319 < box.right) {
    x = x - (box.right + -319);
    box.right = 319;
  }
  box.left = x;
  box.top = y;
  if (saveBits != (BitMap *)0x0) {
    (saveBits->bounds).top = 0;
    (saveBits->bounds).left = 0;
    (saveBits->bounds).right = (box.right + 1) - x;
    (saveBits->bounds).bottom = (box.bottom + 1) - y;
    saveBits->rowBytes = (int)((saveBits->bounds).right + 0xfU & 0xfff0) >> 1;
    saveBits->baseAddr = (*gSpriteOffscreen)->baseAddr;
    SaveScreenBits(&saveBits,x,y);
  }
  StopAnimsInRect(&box);
  FillRectColor(&box,gThePort->bkColor);
  if (gNextFrameStyle == -1) {
    widthThenStyle = RandomFrameStyle();
  }
  else {
    widthThenStyle = gNextFrameStyle;
  }
  DrawWindowFrame(&box,widthThenStyle);
  gNextFrameStyle = -1;
  gThePort->fgColor = COLOR_TEXT;
  DrawWrappedLines(&box,text,lineCount,firstChoice);
  if (contentRect != (Rect *)0x0) {
    InsetRect(&box,5,7);
    contentRect->right = box.right;
    contentRect->bottom = box.bottom;
    contentRect->left = box.left;
    contentRect->top = box.top;
  }
  return firstChoice;
}


// ===== TextWidthNoCodes @ 0001a610

/* TextWidth of text[firstByte .. firstByte + byteCount), skipping '$n' codes.
   [source: window.c]
   ---- analysis note:
   TextWidth of text[firstByte .. firstByte+byteCount) ignoring '$n' colour codes. */

short TextWidthNoCodes(char *text,short firstByte,short byteCount)

{
  int iVar1;
  short sVar2;
  int iVar3;
  char *pcVar4;
  char *text_00;
  
  iVar3 = 0;
  text_00 = text + firstByte;
  pcVar4 = text_00;
  do {
    for (; (0 < byteCount && (*pcVar4 != '$')); pcVar4 = pcVar4 + 1) {
      byteCount = byteCount + -1;
    }
    sVar2 = TextWidth(text_00,0,(int)pcVar4 - (int)text_00);
    iVar3 = sVar2 + iVar3;
    text_00 = pcVar4;
    iVar1 = byteCount;
    if (*pcVar4 == '$') {
      text_00 = pcVar4 + 1;
      iVar1 = byteCount + -1;
      if (('/' < *text_00) && (*text_00 < ':')) {
        text_00 = pcVar4 + 2;
        iVar1 = byteCount + -2;
      }
    }
    byteCount = iVar1;
    pcVar4 = text_00;
  } while (0 < byteCount);
  return iVar3;
}


// ===== WordWrapText @ 0001a678

/* Measures the CR-separated lines (at most 24).  If the widest is wider
   than 190 pixels the text is re-wrapped IN PLACE (spaces become CRs): all
   of it at gWrapWidth if there are no choice lines, else only the lines
   above the choices, at 1.5 x the widest choice line (116..190).
   gWrapWidth is reset to 270.  Returns the widest line's width;
   *lineCount = lines, *firstChoice = the first line that starts with a
   space (choices are indented), -1 if none.
   [source: window.c]
   ---- analysis note:
   Measures the CR-separated lines (widths in a 24-entry array, so at most 24 lines). If the widest
   exceeds 190 px it re-wraps IN PLACE (spaces -> CR): with no choice lines all text at gWrapWidth,
   otherwise only the lines above the choices, at 1.5 x the widest choice line clamped to 116..190.
   Resets gWrapWidth to 270. Returns the widest line width; *lineCount = lines; *firstChoice = first
   line starting with a space (choices are indented), -1 if none. */

short WordWrapText(char *text,short *lineCount,short *firstChoice)

{
  short sVar1;
  int lines;
  int iVar2;
  char *pcVar3;
  char *pcVar4;
  int aiStackY_10034 [32751];
  int wrapWidth;
  int choiceLine;
  int maxWidth;
  short lineWidths [24];
  
  maxWidth = 0;
  choiceLine = -1;
  lines = 0;
  pcVar4 = text;
  while (*pcVar4 != '\0') {
    pcVar3 = pcVar4;
    if ((choiceLine == -1) && (*pcVar4 == ' ')) {
      choiceLine = lines;
    }
    for (; (*pcVar3 != '\0' && (*pcVar3 != '\r')); pcVar3 = pcVar3 + 1) {
    }
    sVar1 = TextWidthNoCodes(pcVar4,0,(int)pcVar3 - (int)pcVar4);
    lineWidths[lines] = sVar1;
    lines = lines + 1;
    pcVar4 = pcVar3;
    if (*pcVar3 == '\r') {
      pcVar4 = pcVar3 + 1;
    }
  }
  for (iVar2 = 0; iVar2 < lines; iVar2 = iVar2 + 1) {
    if (maxWidth < lineWidths[iVar2]) {
      maxWidth = lineWidths[iVar2];
    }
  }
  if (0xbe < maxWidth) {
    if (choiceLine < 0) {
      wrapWidth = gWrapWidth;
      choiceLine = lines;
    }
    else {
      wrapWidth = 0;
      for (iVar2 = choiceLine; iVar2 < lines; iVar2 = iVar2 + 1) {
        if (wrapWidth < lineWidths[iVar2]) {
          wrapWidth = lineWidths[iVar2];
        }
      }
      wrapWidth = (wrapWidth * 3) / 2;
      if (wrapWidth < 0xbf) {
        if (wrapWidth < 0x74) {
          wrapWidth = 0x74;
        }
      }
      else {
        wrapWidth = 0xbe;
      }
    }
    maxWidth = 0;
    iVar2 = 0;
    while( true ) {
      pcVar4 = text;
      if (choiceLine <= iVar2) break;
      while (((*pcVar4 != '\0' && (*pcVar4 != '\r')) &&
             (sVar1 = TextWidthNoCodes(text,0,(int)pcVar4 - (int)text), sVar1 < wrapWidth))) {
        pcVar4 = pcVar4 + 1;
      }
      for (; ((*pcVar4 != '\0' && (*pcVar4 != ' ')) && (*pcVar4 != '\r')); pcVar4 = pcVar4 + -1) {
      }
      sVar1 = TextWidthNoCodes(text,0,(int)pcVar4 - (int)text);
      lineWidths[iVar2] = sVar1;
      if (maxWidth < sVar1) {
        maxWidth = lineWidths[iVar2];
      }
      text = pcVar4;
      if (*pcVar4 == '\0') break;
      if (*pcVar4 != '\r') {
        *pcVar4 = '\r';
        lines = lines + 1;
        choiceLine = choiceLine + 1;
      }
      text = pcVar4 + 1;
      iVar2 = iVar2 + 1;
    }
    while (pcVar4 = text, *text != '\0') {
      for (; (*pcVar4 != '\0' && (*pcVar4 != '\r')); pcVar4 = pcVar4 + 1) {
      }
      sVar1 = TextWidthNoCodes(text,0,(int)pcVar4 - (int)text);
      lineWidths[iVar2] = sVar1;
      if (maxWidth < sVar1) {
        maxWidth = lineWidths[iVar2];
      }
      if (*pcVar4 == '\r') {
        pcVar4 = pcVar4 + 1;
      }
      iVar2 = iVar2 + 1;
      text = pcVar4;
    }
  }
  *lineCount = lines;
  if (lines < choiceLine) {
    choiceLine = -1;
  }
  *firstChoice = choiceLine;
  gWrapWidth = 270;
  return maxWidth;
}


// ===== DrawWindowFrame @ 0001a8ba

/* DrawWindowFrameEx(r, colour, 0).
   [source: window.c]
   ---- analysis note:
   Draws the standard window frame round r in colour: DrawWindowFrameEx(r, colour, 0). */

void DrawWindowFrame(Rect *r,short colour)

{
  DrawWindowFrameEx(r,colour,0);
  return;
}


// ===== DrawWindowFrameEx @ 0001a8da

/* A window frame in colour around box: notched corners (4 pixels, 3 if
   narrow), then four nested outlines (narrow: a thinner, stepped frame).
   [source: window.c]
   ---- analysis note:
   Draws a window frame round r in colour: corner notches 4 px deep (3 if narrow), then three nested
   outlines (narrow == 0) or a narrower two-step frame (narrow != 0). Restores fgColor. */

void DrawWindowFrameEx(Rect *r,short colour,short narrow)

{
  int n;
  short dh;
  short dv;
  Rect box;
  ColorIndex savedColor;
  
  savedColor = gThePort->fgColor;
  if (narrow == 0) {
    n = 4;
  }
  else {
    n = 3;
  }
  box.left = r->left;
  box.top = r->top;
  box.right = r->left + 5;
  box.bottom = n + r->top + 1;
  FillRectColor(&box,colour);
  box.left = r->left + 4;
  box.top = n + r->top;
  box.right = r->left + 6;
  box.bottom = n + r->top + 2;
  FillRectColor(&box,colour);
  box.left = r->right + -5;
  box.top = r->top;
  box.right = r->right;
  box.bottom = n + r->top + 1;
  FillRectColor(&box,colour);
  box.left = r->right + -6;
  box.top = n + r->top;
  box.right = r->right + -4;
  box.bottom = n + r->top + 2;
  FillRectColor(&box,colour);
  box.left = r->right + -5;
  box.top = (r->bottom - n) + -1;
  box.right = r->right;
  box.bottom = r->bottom;
  FillRectColor(&box,colour);
  box.left = r->right + -6;
  box.top = (r->bottom - n) + -2;
  box.right = r->right + -4;
  box.bottom = r->bottom - n;
  FillRectColor(&box,colour);
  box.left = r->left;
  box.top = (r->bottom - n) + -1;
  box.right = r->left + 5;
  box.bottom = r->bottom;
  FillRectColor(&box,colour);
  box.left = r->left + 4;
  box.top = (r->bottom - n) + -2;
  box.right = r->left + 6;
  box.bottom = r->bottom - n;
  FillRectColor(&box,colour);
  gThePort->fgColor = colour;
  box.right = r->right;
  box.bottom = r->bottom;
  box.left = r->left;
  box.top = r->top;
  if (narrow == 0) {
    for (n = 0; n < 3; n = n + 1) {
      FrameRect(&box);
      InsetRect(&box,1,1);
    }
    dv = 1;
    dh = 1;
  }
  else {
    FrameRect(&box);
    InsetRect(&box,1,1);
    FrameRect(&box);
    InsetRect(&box,1,0);
    FrameRect(&box);
    dv = 2;
    dh = 2;
  }
  InsetRect(&box,dh,dv);
  FrameRect(&box);
  gThePort->fgColor = savedColor;
  return;
}


// ===== DrawWrappedLines @ 0001ab6e

/* Draws lineCount lines of text inside box: line i at (10, 14 + 8 i) from
   the box's corner.  '$n' sets the pen colour to n ($3 -> 0, $0 -> 9);
   disabled choice lines are drawn in grey.
   [source: window.c]
   ---- analysis note:
   Draws lineCount lines of text inside box: line i at (10, 14 + 8i) relative to the box; '$n' sets
   the pen colour to n ($3 -> 0, $0 -> 9 = normal text); choice lines (i >= firstChoice) with their
   bit set in gDisabledChoices are greyed (colour 7). */

void DrawWrappedLines(Rect *box,char *text,short lineCount,short firstChoice)

{
  ColorIndex colour;
  int line;
  char *pcVar1;
  char *pcVar2;
  
  SetOrigin(-box->left,-box->top);
  for (line = 0; line < lineCount; line = line + 1) {
    MoveTo(10,line * 8 + 14);
    pcVar1 = text;
    if ((firstChoice <= line) &&
       ((gDisabledChoices & (long)(1 << (line - firstChoice & 0x3fU))) != 0)) {
      gThePort->fgColor = COLOR_DIM;
    }
    do {
      for (; ((*pcVar1 != '\0' && (*pcVar1 != '$')) && (*pcVar1 != '\r')); pcVar1 = pcVar1 + 1) {
      }
      DrawText(gThePort,text,(int)pcVar1 - (int)text);
      text = pcVar1;
      if (((*pcVar1 == '$') && (pcVar2 = pcVar1 + 1, text = pcVar2, '/' < *pcVar2)) &&
         (*pcVar2 < ':')) {
        text = pcVar1 + 2;
        colour = (int)*pcVar2 - 0x30;
        if (colour == COLOR_ENEMY_FLAG) {
          colour = COLOR_BLACK;
        }
        else if (colour == COLOR_BLACK) {
          colour = COLOR_TEXT;
        }
        gThePort->fgColor = colour;
      }
    } while ((*text != '\0') && (pcVar1 = text, *text != '\r'));
    if ((firstChoice <= line) &&
       ((gDisabledChoices & (long)(1 << (line - firstChoice & 0x3fU))) != 0)) {
      gThePort->fgColor = COLOR_TEXT;
    }
    text = text + 1;
  }
  SetOrigin(0,0);
  return;
}


// ===== TrackMenuChoice @ 0001ac94

/* Lets the player pick a choice: rows of rowLines * 8 pixels from line
   firstLine of rect.  The row under the mouse is hilited (colour 9 -> 4),
   disabled rows are skipped; a click flashes the row (4 -> 1) and returns it.
   [source: window.c]
   ---- analysis note:
   Rows of rowLines * 8 pixels from line firstLine of rect; hilites the row under the mouse (9 ->
   4),
   skipping gDisabledChoices; a click flashes it 4 -> 1 and returns the row. */

short TrackMenuChoice(short firstLine,Rect *rect,short rowLines)

{
  int rowHeight;
  short sVar1;
  ulong row;
  int iVar2;
  ulong lastRow;
  int iVar3;
  int choice;
  Rect hilite;
  Point mouse;
  
  lastRow = 0xffffffff;
  rowHeight = rowLines * 8;
  rect->top = firstLine * 8 + rect->top;
  FlushEvents();
  hilite.left = rect->left + 4;
  hilite.right = rect->right + -4;
  choice = -1;
  while (choice == -1) {
    GetMouse(&mouse);
    sVar1 = PtInRect(mouse,rect);
    if (sVar1 == 0) {
      row = 0xffffffff;
    }
    else {
      row = (long)(mouse.v - (rect->top + 1)) / (long)rowHeight & 0xffff;
    }
    iVar3 = (int)lastRow;
    iVar2 = (int)row;
    if (iVar2 != iVar3) {
      if ((-1 < iVar3) && ((gDisabledChoices & (long)(1 << (lastRow & 0x3f))) == 0)) {
        hilite.top = rect->top + iVar3 * rowHeight + 1;
        hilite.bottom = rowHeight + hilite.top + -1;
        HideCursor();
        RecolorRect(&hilite,4,9);
        ShowCursor();
      }
      if ((-1 < iVar2) && ((gDisabledChoices & (long)(1 << (row & 0x3f))) == 0)) {
        hilite.top = rect->top + iVar2 * rowHeight + 1;
        hilite.bottom = rowHeight + hilite.top + -1;
        HideCursor();
        RecolorRect(&hilite,9,4);
        ShowCursor();
      }
    }
    lastRow = row & 0xffff;
    sVar1 = GetNextEventHotkeys(-1,&gEvent);
    if ((((sVar1 != 0) && (gEvent.what == MOUSE_UP)) && (-1 < iVar2)) &&
       ((gDisabledChoices & (long)(1 << (row & 0x3f))) == 0)) {
      HideCursor();
      RecolorRect(&hilite,4,1);
      ShowCursor();
      choice = iVar2;
    }
  }
  return choice;
}


// ===== WaitClickToContinue @ 0001ae1c

/* Waits up to 420 VBLs for a click (then for the release, animating).
   Without a click it shows CStr 255 ("Click to continue...") at (h, v),
   waits for a mouse-up, restores the screen and returns 1; else 0.
   [source: window.c]
   ---- analysis note:
   Flushes events and waits up to 420 VBLs (gVblCount) for a click (then until release, animating).
   Without a click it shows CStr 255 ('Click to continue...') at (h, v), waits for mouseUp, restores
   the screen and returns 1; else 0.
   Named: waits up to 420 VBLs for a click; then shows CStr 0xff "Click to continue..." and waits
   for the button */

short WaitClickToContinue(short h,short v)

{
  ulong uVar1;
  short sVar2;
  Handle clickText;
  BitMap *savePtr;
  BitMap saved;
  ulong deadline;
  Handle text;
  long start;
  
  start = gVblCount;
  savePtr = &saved;
  FlushEvents();
  do {
    GetNextEventHotkeys(-1,&gEvent);
    if (gEvent.what == MOUSE_DOWN) goto LAB_0001ae62;
    uVar1 = gVblCount;
  } while (uVar1 < start + 0x1a4U);
LAB_0001ae80:
  if ((gEvent.what == MOUSE_DOWN) ||
     (clickText = GetCStr(CSTR_CLICK_CONTINUE), clickText == (Handle)0x0)) {
    return 0;
  }
  HLock(clickText);
  DrawTextWindow(h,v,*clickText,(Rect *)0x0,savePtr);
  HUnlock(clickText);
  do {
    GetNextEventHotkeys(-1,&gEvent);
  } while (gEvent.what != MOUSE_UP);
  RestoreScreenBits(&savePtr,h,v);
  return 1;
LAB_0001ae62:
  while (sVar2 = WaitMouseUp(), sVar2 != 0) {
    AnimateScenes();
  }
  goto LAB_0001ae80;
}


// ===== TitleMenu @ 0001af0e

/* The start menu: new career / continue a saved game / famous expedition /
   Hall of Fame, until a career is set up.
   [source: newgame.c]
   ---- analysis note:
   Named: start menu CStr 0x80 (new career / continue saved game / famous expedition / Hall of
   Fame), then name, difficulty (CStr 0x86), special skill (CStr 0x87) and RunIntroScript */

void TitleMenu(void)

{
  ulong uVar1;
  TitleChoice choice;
  short sVar2;
  ushort introSetup;
  short again;
  ushort setup;
  
  again = 1;
  ClearGameState();
  uVar1 = XbiosRandom();
  gDay = (int)((uVar1 & 0xffff) % 0x96) + 0x41;
LAB_0001af3a:
  if (again == 0) {
    if (gGameFlags == GF_NONE) {
      SailingMasterAdvice();
    }
    ClearScreen();
    if (gTitleShown == 0) {
      gTitleShown = 1;
      OpenResFile(RES_FILE_B);
    }
    StopCurrentSound();
    return;
  }
  ClearScreen();
  gDisabledChoices = 0;
  choice = ShowCStrMenu(40,24,CSTR_WELCOME_PIRATES_RETURN_US);
  switch(choice) {
  case TITLE_NEW_CAREER:
    ChooseEraAndStart();
    break;
  case TITLE_LOAD_GAME:
    sVar2 = LoadGameDialog();
    if (sVar2 == 0) goto LAB_0001af3a;
    ClearScreen();
    InitLoadedEra();
    SetCursor(gCursors);
    again = 0;
    break;
  case TITLE_EXPEDITION:
    ChooseFamousExpedition();
    break;
  case TITLE_HALL_OF_FAME:
    goto switchD_0001af74_caseD_3;
  }
  if (again != 0) {
    InitSchedules();
    AskFamilyName(gPlayerName);
    sVar2 = ShowCStrMenuFormatted(96,104,CSTR_MR_WHICH_DIFFICULTY_LEVEL,3,0xe4fa);
    gDifficulty = (Difficulty8)sVar2;
    gStartDifficulty = gDifficulty;
    sVar2 = ShowCStrMenu(56,120,CSTR_WHICH_SPECIAL_ABILITY_DO);
    gSpecialSkill = (char)sVar2 + SKILL_FENCING;
    ClearScreen();
    introSetup = InitNewCareerRandomState();
    again = RunIntroScript(introSetup);
  }
  goto LAB_0001af3a;
switchD_0001af74_caseD_3:
  HallOfFame(HOF_SHOW_ONLY,HOF_SHOW_ONLY);
  goto LAB_0001af3a;
}


// ===== ClearGameState @ 0001b084

/* Zeroes the voyage state, the prisoners, the player state, the party,
   the mission, the villains, the hidden sites and the other parties.
   [source: newgame.c]
   ---- analysis note:
   Named: zeroes voyage state, prisoners, player state, gParty, mission, villains, hidden sites,
   other parties */

void ClearGameState(void)

{
  int iVar1;
  VoyageState *pVVar2;
  CaptainId *pCVar3;
  undefined1 *puVar4;
  Party *pPVar5;
  
  pVVar2 = &gVoyageState;
  for (iVar1 = 0; iVar1 < 0xa0; iVar1 = iVar1 + 1) {
    *(undefined1 *)&pVVar2->unused00 = 0;
    pVVar2 = (VoyageState *)((long)&pVVar2->unused00 + 1);
  }
  pCVar3 = gPrisoners;
  for (iVar1 = 0; iVar1 < 8; iVar1 = iVar1 + 1) {
    pCVar3->rank = 0;
    pCVar3->pirate = 0;
    pCVar3->nation = 0;
    pCVar3->name = 0;
    pCVar3 = pCVar3 + 1;
  }
  puVar4 = &gPlayerState;
  for (iVar1 = 0; iVar1 < 0x104; iVar1 = iVar1 + 1) {
    *puVar4 = 0;
    puVar4 = puVar4 + 1;
  }
  pPVar5 = &gParty;
  for (iVar1 = 0; iVar1 < 0x1c; iVar1 = iVar1 + 1) {
    pPVar5->x = 0;
    pPVar5 = (Party *)&pPVar5->y;
  }
  gMission.type = MISSION_NONE;
  for (iVar1 = 0; iVar1 < 4; iVar1 = iVar1 + 1) {
    gVillains[iVar1].nationPlus1 = 0;
  }
  for (iVar1 = 0; iVar1 < 3; iVar1 = iVar1 + 1) {
    gHiddenSites[iVar1].pieces = 0;
    gOtherParties[iVar1].shipCount = 0;
  }
  gVoyageResume = RESUME_NEW;
  return;
}


// ===== InitLoadedEra @ 0001b138

/* After loading a game: town count, the era's tables, the current city, the map.
   [source: newgame.c]
   ---- analysis note:
   Named: after loading: town count, LoadMainTables(gEra), current city (marked known), LoadMapData
    */

void InitLoadedEra(void)

{
  gGameFlags = gGameFlags | GF_LOADED_GAME;
  gTownCount = gCityData.cityCount + -2;
  LoadMainTables((uint)gEra);
  gCurrentCityIndex = (uint)gSavedCityIndex;
  gCurrentCity = gCityData.cities + (int)gCurrentCityIndex;
  gCurrentCity->flags = gCurrentCity->flags | CITY_KNOWN;
  LoadMapData();
  return;
}


// ===== LoadCities @ 0001b19c

/* Copies the 'City' resource of an era into gCityData.
   [source: newgame.c]
   ---- analysis note:
   LoadCities(era id): City resource -> gCityHeader (routes, count, 28-byte records). */

void LoadCities(short era)

{
  Handle theResource;
  
  theResource = GetResource(RT_CITY,era);
  if (*theResource == (Ptr)0x0) {
    LoadResource(theResource);
  }
  BlockMove(*theResource,&gCityData,0x4ba);
  if (gMemSizeClass == MEM_SMALL) {
    ReleaseResource(theResource);
  }
  else {
    HUnlock(theResource);
    HPurge(theResource);
  }
  gTownCount = gCityData.cityCount + -2;
  return;
}


// ===== LoadMainTables @ 0001b224

/* Copies the 'Main' resource of an era into gMainTables; lets the others go.
   [source: newgame.c]
   ---- analysis note:
   LoadMainTables(era id): Main resource (512 bytes) -> gMainTables. */

void LoadMainTables(short era)

{
  Handle mainRes;
  short otherEra;
  Handle res;
  
  mainRes = GetResource(RT_MAIN,era);
  if (*mainRes == (Ptr)0x0) {
    LoadResource(mainRes);
  }
  BlockMove(*mainRes,&gMainTables,0x200);
  if (gMemSizeClass == MEM_SMALL) {
    ReleaseResource(mainRes);
  }
  else {
    HUnlock(mainRes);
    HPurge(mainRes);
  }
  for (otherEra = 0; otherEra < 7; otherEra = otherEra + 1) {
    if ((otherEra != 1) && (otherEra != era)) {
      mainRes = GetResource(RT_MAIN,otherEra);
      if (gMemSizeClass == MEM_SMALL) {
        ReleaseResource(mainRes);
      }
      else {
        HUnlock(mainRes);
        HPurge(mainRes);
      }
    }
  }
  return;
}


// ===== ChooseEraAndStart @ 0001b306

/* A new career: the era (a special period or the default 1660), then the nationality.
   [source: newgame.c]
   ---- analysis note:
   Named: CStr 0x82/0x83 (special historical period / select time period), LoadCities +
   LoadMainTables + ChooseStartingSetup + ApplyStartingSetup */

void ChooseEraAndStart(void)

{
  short sVar1;
  CharSetup **setup;
  short era;
  
  sVar1 = ShowCStrMenu(16,8,CSTR_DO_WISH_SELECT_SPECIAL);
  if (sVar1 == PERIOD_YES) {
    era = ShowCStrMenu(16,8,CSTR_SELECT_TIME_PERIOD);
    if (era != 0) {
      era = era + 1;
    }
  }
  else {
    era = 5;
  }
  gEra = (Era8)era;
  gGameFlags = GF_NONE;
  LoadCities(era);
  LoadMainTables(era);
  setup = ChooseStartingSetup(era);
  ApplyStartingSetup(setup);
  HPurge((Handle)setup);
  return;
}


// ===== ChooseFamousExpedition @ 0001b3a2

/* A famous expedition: Char 17..22 from a menu, with its own era and date.
   [source: newgame.c]
   ---- analysis note:
   Menu (CStr 129) -> Char 17..22, loads its era's cities and tables, applies it. */

void ChooseFamousExpedition(void)

{
  Handle h;
  short sVar1;
  CharSetup **setup;
  
  h = GetCStr(CSTR_SELECT_EXPEDITION);
  HLock(h);
  sVar1 = ShowTextMenuDoubleRows(16,16,*h);
  gSetupId = (char)sVar1 + CHAR_JOHN_HAWKINS;
  HUnlock(h);
  gGameFlags = GF_FAMOUS_EXPEDITION;
  setup = (CharSetup **)GetResource(RT_CHAR,(uint)gSetupId);
  if (*setup == (CharSetup *)0x0) {
    LoadResource((Handle)setup);
  }
  sVar1 = (*setup)->era;
  LoadCities(sVar1);
  LoadMainTables(sVar1);
  ApplyStartingSetup(setup);
  gEra = (Era8)sVar1;
  gDay = (*setup)->day;
  gDiscontent = (undefined1)(*setup)->discontent;
  ReleaseResource((Handle)setup);
  return;
}


// ===== ChooseStartingSetup @ 0001b48e

/* Offers the era's setups (one per nationality) and returns the chosen
   one's handle; gSetupId = its id.
   [source: newgame.c]
   ---- analysis note:
   Offers up to 4 Char setups from gSetupChoices[era] (CStr 'Which nationality will you choose?':
   one setup
   per nationality), returns the chosen one's handle; gSetupId = the choice. */

CharSetup ** ChooseStartingSetup(short era)

{
  CharSetup **res;
  short choice;
  int i;
  Handle menu;
  CharSetup **setups [4];
  
  menu = GetCStr(CSTR_WHICH_NATIONALITY_WILL_CHOOSE);
  HandToHand(&menu);
  for (i = 0; i < 4; i = i + 1) {
    if (gSetupChoices[era][i] == CHAR_NONE) {
      setups[i] = (CharSetup **)0x0;
    }
    else {
      AppendCStringToHandle(menu,sTwoSpaces);
      res = (CharSetup **)GetResource(RT_CHAR,(int)(char)gSetupChoices[era][i]);
      setups[i] = res;
      if (*setups[i] == (CharSetup *)0x0) {
        LoadResource((Handle)setups[i]);
      }
      HLock((Handle)setups[i]);
      AppendCStringToHandle(menu,(*setups[i])->name);
      HUnlock((Handle)setups[i]);
      AppendCStringToHandle(menu,sNewline);
    }
  }
  choice = ShowMenuHandle(80,40,menu);
  DisposeHandle(menu);
  gSetupId = gSetupChoices[era][choice];
  for (i = 0; i < 4; i = i + 1) {
    if ((i != choice) && (setups[i] != (CharSetup **)0x0)) {
      if (gMemSizeClass == MEM_SMALL) {
        ReleaseResource((Handle)setups[i]);
      }
      else {
        HUnlock((Handle)setups[i]);
        HPurge((Handle)setups[i]);
      }
    }
  }
  return setups[choice];
}


// ===== InitSchedules @ 0001b652

/* The date and the schedules: the treasure fleet's and silver train's
   positions on their routes, the villains' name list, and a first log of
   the relations between the nations.
   [source: newgame.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void InitSchedules(void)

{
  Relation8 RVar1;
  ulong uVar2;
  int dayStep;
  byte bVar3;
  int natB;
  int n;
  LogEntry *entry;
  short routePos;
  short logDay;
  
  entry = gLog;
  gWounds = 0;
  gYearsElapsed = (undefined1)((long)gDay / 0x168);
  routePos = (gEra & 1) * 2 + (gDay % 0x168) / 0xf + -0x12;
  if (routePos < 0) {
    routePos = routePos + 0x18;
  }
  gTreasureFleetRoutePos = (byte)routePos;
  if (routePos < 0xf) {
    gTreasureFleetTown = gCityData.treasureFleetRoute[routePos];
  }
  else {
    gTreasureFleetTown = 0xff;
  }
  routePos = (gEra & 1) * 2 + (gDay % 0x168) / 0xf + -6;
  if (routePos < 0) {
    routePos = routePos + 0x18;
  }
  gSilverTrainRoutePos = (byte)routePos;
  if (routePos < 0xf) {
    gSilverTrainTown = gCityData.silverTrainRoute[routePos];
  }
  else {
    gSilverTrainTown = 0xff;
  }
  uVar2 = XbiosRandom();
  gNameListSel = (byte)uVar2 & 3;
  n = gDay - gDay % 0x168;
  dayStep = (gDay - n) / 6;
  logDay = n + dayStep / 2;
  gLogCount = 0;
  for (n = 0; n < 3; n = n + 1) {
    natB = n;
    while (natB = natB + 1, natB < 4) {
      RVar1 = gNationMatrix[n][natB];
      gLogCount = gLogCount + 1;
      entry->day = logDay;
      if (RVar1 == RELATION_PEACE) {
        uVar2 = XbiosRandom();
        entry->type = (char)((uVar2 & 0xffff) % 5) + LOG_INDIAN_ATTACK;
        if (gTownCount == 0) {
          bVar3 = 0;
        }
        else {
          uVar2 = XbiosRandom();
          bVar3 = (byte)((uVar2 & 0xffff) % (ulong)gTownCount);
        }
      }
      else {
        entry->type = RVar1 + 0x11;
        bVar3 = (char)natB + (char)n * '\x04';
      }
      entry->param = bVar3;
      logDay = dayStep + logDay;
      entry = entry + 1;
    }
  }
  return;
}


// ===== AskFamilyName @ 0001b85c

/* The family-name dialog: CStr 133 with a Continue button and a text field
   preset to "Incognito".  Return, Enter or the button end it; at most 11
   characters.  The name is copied to name.
   BUG (original): DrawWrappedLines is called without firstChoice.
   [source: newgame.c]
   ---- analysis note:
   Family-name dialog: CStr 0x85 + Continue (CStr 0x43) + a TE field preset to CStr 0x42
   'Incognito'.
   Return / Enter or the button end it; at most 11 characters (SysBeep). Copies the text to name
   (terminated). */

void AskFamilyName(char *name)

{
  TEHandle hTE;
  int len;
  short hit;
  char key;
  undefined2 uVar1;
  undefined2 uVar2;
  undefined4 in_stack_ffffffc0;
  EventRecord ev;
  Handle text;
  Rect buttonRect;
  Rect fieldRect;
  Rect box;
  int boxHeight;
  int boxWidth;
  short textWidth;
  short firstChoice;
  int lineCount;
  
  hit = (short)((ulong)in_stack_ffffffc0 >> 0x10);
  text = GetCStr(CSTR_WHAT_FAMILY_NAME);
  HLock(text);
  textWidth = WordWrapText(*text,&lineCount,&firstChoice);
  boxWidth = textWidth + 0x14;
  boxHeight = lineCount * 8 + 0x38;
  box.left = 40;
  box.top = 80;
  box.right = textWidth + 60;
  box.bottom = lineCount * 8 + 136;
  FillRectColor(&box,gThePort->bkColor);
  DrawWindowFrame(&box,9);
                    /* BUG (original): DrawWrappedLines is called with only box, text, lineCount (10
                       bytes pushed); firstChoice is read from the caller's stack above the
                       arguments. */
  DrawWrappedLines(&box,*text,lineCount,hit);
  HUnlock(text);
  HPurge(text);
  buttonRect.right = box.right + -36;
  buttonRect.left = box.right + -112;
  buttonRect.bottom = box.bottom + -10;
  buttonRect.top = box.bottom + -26;
  ShowSingleButton(&buttonRect,CSTR_CONTINUE);
  fieldRect.bottom = box.top + lineCount * 8;
  fieldRect.top = fieldRect.bottom + 11;
  fieldRect.bottom = fieldRect.bottom + 25;
  fieldRect.left = box.left + 36;
  fieldRect.right = box.right + -36;
  FrameRect(&fieldRect);
  InsetRect(&fieldRect,3,3);
  hTE = TENew(&fieldRect);
  text = GetCStr(CSTR_INCOGNITO);
  HLock(text);
  uVar1 = (undefined2)((ulong)hTE >> 0x10);
  uVar2 = SUB42(hTE,0);
  len = strlen(*text);
  TESetText(*text,(long)len,(TEHandle)CONCAT22(uVar1,uVar2));
  HUnlock(text);
  HPurge(text);
  TESetSelect(0,0x32,hTE);
  TEUpdate(&fieldRect,hTE);
  TEActivate(hTE);
  FlushEvents();
  do {
    while( true ) {
      do {
        while( true ) {
          do {
            TEIdle(hTE);
            hit = GetNextEventHotkeys(-1,&ev);
          } while (hit == 0);
          if (ev.what != KEY_DOWN) break;
          key = (char)ev.message;
          if ((key == '\r') || (key == '\x03')) goto LAB_0001bb7e;
          if ((((*hTE)->teLength < 0xb) || (key < ' ')) || ((*hTE)->selStart != (*hTE)->selEnd)) {
            TEKey((int)key,hTE);
          }
          else {
            SysBeep();
          }
        }
      } while (ev.what != MOUSE_DOWN);
      LocalToGlobal(&ev.where);
      hit = PtInSingleButton(ev.where);
      if (hit != 0) break;
      hit = PtInRect(ev.where,&fieldRect);
      if (hit != 0) {
        TEClick(ev.where,(uint)((ev.modifiers & MOD_SHIFT) != MOD_NONE),hTE);
      }
    }
    hit = TrackSingleButton(ev.where);
  } while (hit == 0);
LAB_0001bb7e:
  text = TEGetText(hTE);
  strncpy(name,*text,(*hTE)->teLength);
  name[(*hTE)->teLength] = '\0';
  TEDeactivate(hTE);
  TEDispose(hTE);
  MaybeDisposeSingleButton();
  return;
}


// ===== ApplyStartingSetup @ 0001bbde

/* Copies a 'Char' setup into the party, ships, reputation, ranks and the
   nation matrix; picks one of its 4 start positions and the nearest town.
   [source: newgame.c]
   ---- analysis note:
   Copies a Char record into the party block, ship list, reputation, ranks, nation
   matrix; picks one of 4 start positions and the nearest town. */

void ApplyStartingSetup(CharSetup **setup)

{
  uint uVar1;
  ulong uVar2;
  CharSetup *sp;
  
  sp = *setup;
  BlockMove(&sp->crew,&gParty.crew,0xd);
  BlockMove(sp->ships,gParty.ships,8);
  BlockMove(sp->reputation,gReputation,5);
  gReputation[4] = -1;
  gPersonalGold10 = 0x14;
  BlockMove(sp->rank,gRank,5);
  BlockMove(sp->nationMatrix,gNationMatrix,0x10);
  uVar2 = XbiosRandom();
  uVar1 = (uint)uVar2 & 3;
  gParty.x = sp->startPos[(int)uVar1].x;
  gParty.y = sp->startPos[(int)uVar1].y;
  gCurrentCityIndex = NearestTown((uint)gParty.x,(uint)gParty.y,gTownCount);
  gSavedCityIndex = (byte)gCurrentCityIndex;
  gCurrentCity = gCityData.cities + gCurrentCityIndex;
  gCurrentCity->flags = gCurrentCity->flags | CITY_KNOWN;
  return;
}


// ===== RunIntroScript @ 0001bd10

/* Runs the intro script of the starting setup ('Data' 0: one script per
   setup, each ended by -1).  An op < 0 clears the screen first:
     0 end, 'a' a sword fight, '2'..'7' a picture, ')' AskMonth,
     '*' the quiz answer, 6 "gotten off to a rather unpromising start?",
     anything else a text (CStr op).
   Returns 0 to start the career, 1 to go back to the title menu.
   [source: newgame.c]
   ---- analysis note:
   Interprets Data 0: one intro story/quiz script per starting setup (see open_data.md). */

short RunIntroScript(ushort setup)

{
  sbyte sVar1;
  CStrId id;
  short sVar2;
  uint script;
  sbyte *psVar3;
  short textCount;
  MeleeRecord rec;
  short year;
  char *playerName;
  char *cityName;
  Handle fleetWord;
  IntroScriptResource **res;
  ushort result;
  char op;
  char rawOp;
  City *city;
  sbyte *ip;
  
  city = gCityData.cities + (int)(setup & 0x3f);
  result = 0xffff;
  textCount = 0;
  if ((setup & 0x40) == 0) {
    id = CSTR_TREASURE_FLEET;
  }
  else {
    id = CSTR_SILVER_TRAIN;
  }
  fleetWord = GetCStr(id);
  HNoPurge(fleetWord);
  cityName = city->name;
  year = (uint)gEra * 0x14 + 0x618;
  playerName = gPlayerName;
  res = (IntroScriptResource **)GetResource(RT_DATA,DATA_INTRO_SCRIPTS);
  if (*res == (IntroScriptResource *)0x0) {
    LoadResource((Handle)res);
  }
  HLock((Handle)res);
  ip = (*res)->code;
  if (gSetupId < CHAR_JOHN_HAWKINS) {
    script = 0;
    while( true ) {
      psVar3 = ip;
      if (gSetupId <= script) break;
      do {
        ip = psVar3 + 1;
        sVar1 = *psVar3;
        psVar3 = ip;
      } while (sVar1 != -1);
      script = script + 1;
    }
  }
  do {
    while( true ) {
      while( true ) {
        while( true ) {
          while( true ) {
            while( true ) {
              while( true ) {
                if (result != 0xffff) {
                  HUnlock((Handle)res);
                  if (gMemSizeClass == MEM_SMALL) {
                    ReleaseResource((Handle)res);
                  }
                  else {
                    HUnlock((Handle)res);
                    HPurge((Handle)res);
                  }
                  return result;
                }
                psVar3 = ip + 1;
                rawOp = *ip;
                if (rawOp < '\0') {
                  op = -rawOp;
                }
                else {
                  op = rawOp;
                }
                ip = psVar3;
                if (op != 'a') break;
                StopCurrentSound();
                Melee(ANIM_DECK,&rec);
                PlaySelectedSound(TUNE_GROUP_GOOD_NEWS,2);
              }
              if (rawOp != '\0') break;
              result = 0;
            }
            if ((op < '2') || ('7' < op)) break;
            if (rawOp < '\0') {
              ClearScreen();
            }
            if (op == '4') {
              op = '\x16';
            }
            PreloadResource(RT_ANIM,(int)op);
            PreloadResource(RT_CSTR,(int)*psVar3);
            DrawPicture(80,72,(int)op);
            if (op == '\x16') {
              Setcolor(COLOR_FLAG,gNationFlagColors[(int)(uint)gParty.nation]);
            }
          }
          gNextFrameStyle = 9;
          if (op != ')') break;
          sVar2 = AskMonth();
          gSetupId = ((char)sVar2 + '\x02') * '\x02';
        }
        if (op != '*') break;
        sVar2 = ShowCStrMenu(96,96,CSTR_MORE_PRECISE_WILL_ARRIVE);
        gSetupId = (char)sVar2 + '\x02' + gSetupId;
        LoadMapData();
        CheckQuizAnswer(&rec.menP);
        if (gDifficulty == DIFFICULTY_DUELIST) {
          do {
            psVar3 = ip + 1;
            sVar1 = *ip;
            ip = psVar3;
          } while (sVar1 != 0);
        }
        ClearScreen();
        ip = psVar3;
      }
      if (op != '\x06') break;
      sVar2 = ShowCStrMenu(90,100,CSTR_GOTTEN_OFF_RATHER_UNPROMISING);
      result = (ushort)(sVar2 == 0);
    }
    ShowCStrWindowFormatted
              (-1,2,(int)op,fleetWord,(int)((ulong)cityName >> 0x10),(int)cityName,year,
               (int)((ulong)playerName >> 0x10),(int)playerName);
    textCount = textCount + 1;
    if (textCount == 1) {
      sVar2 = 1;
LAB_0001bfdc:
      PlaySelectedSound(TUNE_GROUP_GOOD_NEWS,sVar2);
    }
    else if (textCount == 2) {
      sVar2 = 2;
      goto LAB_0001bfdc;
    }
    WaitClickToContinue(96,176);
  } while( true );
}


// ===== SailingMasterAdvice @ 0001c040

/* The sailing master's advice at the start: for every other nation the
   nearest city, with its distance (a few / many days) and direction.
   [source: newgame.c]
   ---- analysis note:
   Named: CStr 0x88/0x89: the nearest city of every other nation with distance (CStr 0x47/0x48) and
   direction (CSt# 0x1b) */

void SailingMasterAdvice(void)

{
  uint cityX;
  uint cityY;
  int iVar4;
  char *pcVar1;
  Handle advice;
  CStrId id;
  Handle ppcVar2;
  char *pcVar3;
  Size size;
  int iVar5;
  int iVar6;
  uint nation;
  long lVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  char *pcVar10;
  char dirNS [16];
  char dirEW [16];
  char buf [128];
  Handle line;
  Handle text;
  Handle distWord;
  short dy;
  short dx;
  short dist;
  ushort curY;
  ushort curX;
  short bestDist [4];
  short nearest [4];
  
  ClearScreen();
  for (iVar5 = 0; iVar5 < 4; iVar5 = iVar5 + 1) {
    nearest[iVar5] = -1;
    bestDist[iVar5] = 0x7fff;
  }
  cityX = (uint)gCurrentCity->x;
  cityY = (uint)gCurrentCity->y;
  lVar7 = 0x39bd4;
  for (iVar5 = 0; iVar5 < gTownCount; iVar5 = iVar5 + 1) {
    if (iVar5 != gCurrentCityIndex) {
      if (cityY < *(byte *)(lVar7 + 2)) {
        iVar6 = -(cityY - *(byte *)(lVar7 + 2));
      }
      else {
        iVar6 = cityY - *(byte *)(lVar7 + 2);
      }
      if (cityX < *(byte *)(lVar7 + 1)) {
        iVar4 = -(cityX - *(byte *)(lVar7 + 1));
      }
      else {
        iVar4 = cityX - *(byte *)(lVar7 + 1);
      }
      if (iVar6 + iVar4 < bestDist[(int)(uint)*(byte *)(lVar7 + 3)]) {
        bestDist[(int)(uint)*(byte *)(lVar7 + 3)] = iVar6 + iVar4;
        nearest[(int)(uint)*(byte *)(lVar7 + 3)] = iVar5;
      }
    }
    lVar7 = lVar7 + 0x1c;
  }
  pcVar1 = FormatIndString(buf,CSTL_NATION_ADJ,(uint)gCurrentCity->nation);
  uVar8 = (undefined2)((ulong)pcVar1 >> 0x10);
  uVar9 = SUB42(pcVar1,0);
  pcVar1 = gCurrentCity->name;
  advice = GetCStr(CSTR_SAILING_MASTER_TAKES_ASIDE);
  advice = FormatHandle(advice,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1,uVar8,uVar9);
  for (nation = 0; (int)nation < 4; nation = nation + 1) {
    if ((nation != gCurrentCity->nation) && (nearest[(int)nation] != -1)) {
      lVar7 = (long)nearest[(int)nation];
      dx = gCityData.cities[lVar7].x - cityX;
      dy = gCityData.cities[lVar7].y - cityY;
      if (dy < 0) {
        iVar5 = -dy;
      }
      else {
        iVar5 = dy;
      }
      if (dx < 0) {
        iVar6 = -dx;
      }
      else {
        iVar6 = dx;
      }
      if (iVar5 * 2 < iVar6) {
        dy = 0;
      }
      if (dx < 0) {
        iVar5 = -dx;
      }
      else {
        iVar5 = dx;
      }
      if (dy < 0) {
        iVar6 = -dy;
      }
      else {
        iVar6 = dy;
      }
      if (iVar5 * 2 < iVar6) {
        dx = 0;
      }
      dirEW[0] = '\0';
      dirNS[0] = '\0';
      if (dy < 0) {
        FormatIndString(dirNS,CSTL_DIRECTIONS,DIR_NORTH);
      }
      if (0 < dy) {
        FormatIndString(dirNS,CSTL_DIRECTIONS,DIR_SOUTH);
      }
      if (dx < 0) {
        FormatIndString(dirEW,CSTL_DIRECTIONS,DIR_WEST);
      }
      if (0 < dx) {
        FormatIndString(dirEW,CSTL_DIRECTIONS,DIR_EAST);
      }
      if (dx < 0) {
        dx = -dx;
      }
      if (dy < 0) {
        dy = -dy;
      }
      if (dx + dy < 31) {
        id = CSTR_A_FEW;
      }
      else {
        id = CSTR_MANY;
      }
      ppcVar2 = GetCStr(id);
      pcVar1 = dirEW;
      pcVar10 = dirNS;
      uVar8 = (undefined2)((ulong)ppcVar2 >> 0x10);
      uVar9 = SUB42(ppcVar2,0);
      lVar7 = lVar7 * 0x1c + 0x39be0;
      pcVar3 = FormatIndString(buf,CSTL_NATION_ADJ,nation);
      ppcVar2 = GetCStr(CSTR_CLOSEST_CITY_WHICH_LIES);
      ppcVar2 = FormatHandle(ppcVar2,pcVar3,(int)((ulong)lVar7 >> 0x10),(int)lVar7,uVar8,uVar9,
                             (int)((ulong)pcVar10 >> 0x10),(int)pcVar10,(int)((ulong)pcVar1 >> 0x10)
                             ,(int)pcVar1);
      AppendHandleToString(advice,ppcVar2);
      DisposeHandle(ppcVar2);
    }
  }
  size = GetHandleSize(advice);
  SetHandleSize(advice,size + -2);
  PtrAndHand(sAdviceTail,advice,3);
  HLock(advice);
  gNextFrameStyle = 4;
  ShowTextWindow(-1,24,*advice);
  WaitClickToContinue(96,176);
  DisposeHandle(advice);
  return;
}


// ===== AskMonth @ 0001c3f2

/* The first question of the intro quiz: "When will the treasure fleet
   arrive?" in a box at (8, 88)-(258, 165) with the 12 months in two
   columns.  Returns the month clicked, 0..11.
   [source: newgame.c]
   ---- analysis note:
   Intro quiz, first question: "When will the treasure fleet arrive?" (CSTR_CAREFULLY_CONSULT) in a
   framed box (8, 88, 258, 165), with the 12 month names (CSTL_MONTHS_QUOTED) in two columns of 6 at
   x 14 / 134, y 30..70 (8 apart). Returns the clicked month 0..11 (SelectMonthFromGrid on the box
   inset by 4, 7). RunIntroScript (op ')') turns it into gSetupId = (month + 2) * 2, adds the early
   / late answer (op '*', CSTR_MORE_PRECISE_WILL_ARRIVE) and checks it with CheckQuizAnswer. */

short AskMonth(void)

{
  Handle text;
  short sVar1;
  int i;
  Handle h;
  short firstChoice;
  short lineCount;
  char str [64];
  Rect box;
  
  box.left = 8;
  box.top = 88;
  box.right = 258;
  box.bottom = 165;
  StopAnimsInRect(&box);
  FillRectColor(&box,gThePort->bkColor);
  DrawWindowFrame(&box,9);
  text = GetCStr(CSTR_CAREFULLY_CONSULT);
  HLock(text);
  WordWrapText(*text,&lineCount,&firstChoice);
  DrawWrappedLines(&box,*text,lineCount,firstChoice);
  SetOrigin(-box.left,-box.top);
  for (i = 0; i < 0xc; i = i + 1) {
    MoveTo((i / 6) * 0x78 + 14,(i % 6 + 2) * 8 + 14);
    FormatIndString(str,CSTL_MONTHS_QUOTED,i);
    DrawCString(str);
  }
  SetOrigin(0,0);
  InsetRect(&box,4,7);
  sVar1 = SelectMonthFromGrid(&box,0xc);
  return sVar1;
}


// ===== SelectMonthFromGrid @ 0001c53a

/* Lets the player click one of count months in AskMonth's grid; returns it.
   [source: newgame.c]
   ---- analysis note:
   Named: mouse selection in the 2x6 month grid of AskMonth (CSt# 0x1f), returns the month 0..11 */

short SelectMonthFromGrid(Rect *grid,short count)

{
  short sVar1;
  int month;
  EventRecord event;
  Rect hitRect;
  Rect cellRect;
  Point where;
  short result;
  short hilited;
  short cell;
  
  result = -2;
  hitRect.left = 0;
  hitRect.top = 16;
  hitRect.right = 239;
  hitRect.bottom = 63;
  hilited = count + 1;
  while (result == -2) {
    SetOrigin(0,0);
    GetNextEventHotkeys(-1,&event);
    SetOrigin(-grid->left,-grid->top);
    where = event.where;
    LocalToGlobal(&where);
    sVar1 = PtInRect(where,&hitRect);
    if (sVar1 == 0) {
      month = -1;
    }
    else {
      month = (where.h / 0x78) * 6 + where.v / 8 + -2;
    }
    if (month != hilited) {
      if ((-1 < hilited) && (hilited < count)) {
        GetMonthCellRect(&cellRect,hilited);
        HideCursor();
        RecolorRect(&cellRect,4,9);
        ShowCursor();
      }
      if ((-1 < month) && (month < count)) {
        GetMonthCellRect(&cellRect,month);
        HideCursor();
        RecolorRect(&cellRect,9,4);
        ShowCursor();
      }
    }
    hilited = month;
    if (((event.what == MOUSE_UP) && (-1 < month)) && (month < count)) {
      HideCursor();
      RecolorRect(&cellRect,4,1);
      ShowCursor();
      result = month;
    }
  }
  SetOrigin(0,0);
  return result;
}


// ===== GetMonthCellRect @ 0001c6e6

/* The rectangle of month n in AskMonth's grid.
   [source: newgame.c]
   ---- analysis note:
   Named: rectangle of month n in the AskMonth grid */

void GetMonthCellRect(Rect *r,short month)

{
  r->left = (month / 6) * 0x78 + 5;
  r->top = (month % 6 + 2) * 8 + 1;
  r->right = r->left + 115;
  r->bottom = r->top + 7;
  return;
}


// ===== VoyageEvent @ 0001c732

/* Handles the map engine's exit code: sail ho (an encounter, or the town's
   alert rises when avoided), food running low, a reef, the voyage's end, or
   the travel menu. Returns 1 only when the voyage ends.
   [source: voyage.c]
   ---- analysis note:
   Handles the map engine's exit code: 1 sail ho (SeaEncounter / StartSeaBattle, avoided -> town
   alert +16), 2 food (cap 20 days; none left -> CStr 307, 5 tons, a third of the crew leaves; else
   CStr 161), 3 reef (CStr 308, flagship lost, crew capped at fleet capacity), 4 voyage ends
   (gPartyLocation |= 2, returns 1), 5 nothing, other: TravelMenu. Returns 1 only for 4, which ends
   SailVoyage's loop.
   Game rules, see analysis/game_rules.md */

short VoyageEvent(VoyageEventCode event)

{
  short sVar1;
  uint capacity;
  uint i;
  Point centre;
  Point savedMouse;
  short level;
  
  if (event != VOYAGE_NONE) {
    GetMouse(&savedMouse);
    GlobalToLocal(&savedMouse);
    centre.h = 160;
    centre.v = 80;
    SetMousePosition(&centre);
    ShowCursor();
    switch(event) {
    case VOYAGE_SAIL_HO:
      do {
        sVar1 = WaitMouseUp();
      } while (sVar1 != 0);
      sVar1 = SeaEncounter(&level);
      if (sVar1 == 0) {
        gTownAlert = gTownAlert + 0x10;
      }
      else {
        StartSeaBattle((SeaBattleBlock *)0x0,0,level);
      }
      break;
    case VOYAGE_FOOD:
      if (0x14 < gVoyageState.foodDays) {
        gVoyageState.foodDays = 0x14;
      }
      if (gVoyageState.foodDays == 0) {
        ShowCStrWindow(32,32,CSTR_CREW_STARVING_SURLY_GROUP);
        WaitClickToContinue(96,176);
        gParty.foodTons = 5;
        CrewLeaves(gParty.crew / 3);
      }
      else {
        ShowCStrWindowFormatted(16,32,CSTR_CAPTAIN_WE_ONLY_DAYS,gVoyageState.foodDays);
        WaitClickToContinue(96,176);
      }
      break;
    case VOYAGE_REEF:
      ShowCStrWindow(32,40,CSTR_JARRING_CRASH_ONE_SHIPS);
      WaitClickToContinue(96,176);
      RemoveShip((int)gMoveHistory_gLandUnits[0].x._0_1_,0,0);
      capacity = 0;
      for (i = 0; i < gParty.shipCount; i = i + 1) {
        capacity = (gParty.ships[(int)i].type + 2) * 0x20 + capacity;
      }
      if (capacity < gParty.crew) {
        gParty.crew = capacity;
      }
      break;
    case VOYAGE_END:
      gPartyLocation = gPartyLocation | LOC_IN_PORT;
      return 1;
    default:
      do {
        sVar1 = WaitMouseUp();
      } while (sVar1 != 0);
      TravelMenu();
    }
    HideCursor();
    SetMousePosition(&savedMouse);
    ClearScreen();
  }
  return 0;
}


// ===== SailVoyage @ 0001c91c

/* The voyage loop: sets up the map engine's block for a new or a resumed
   voyage, loads the sprites, runs MapVoyageEngine, takes the position and
   the town back, lets the days pass, and repeats until VoyageEvent ends the
   voyage.
   [source: voyage.c]
   ---- analysis note:
   Voyage loop: InitBattleStruct(&gVoyageState, 2 navigation, 0); new voyage (initState 0) or
   resume; loads Sprite resources 37-40, 43, 46, 47; MapVoyageEngine(&gVoyageState); copies onLand,
   cityOfs, townAlert back; AdvanceDays(frames / 64 + 1); repeats until VoyageEvent(gEngineResult)
   returns non-zero.
   Game rules, see analysis/game_rules.md */

void SailVoyage(void)

{
  int iVar1;
  short done;
  Point mousePt;
  
  HideCursor();
  do {
    CheckCrewAndHold();
    if ((char)gVoyageResume < '\x02') {
      InitBattleStruct((EngineBlock *)&gVoyageState,SKILL_NAVIGATION,0);
      if (((gVoyageResume != RESUME_NEW) && (gVoyageState.fineX == 0)) && (gVoyageState.fineY == 0))
      {
        gVoyageResume = RESUME_NEW;
      }
    }
    if (gVoyageResume == RESUME_NEW) {
      gVoyageState.speed = 0;
      gVoyageState.townCount = gTownCount;
      gVoyageState.cityOfs = (int)gCurrentCity + -0x7d1c;
      gVoyageState.unused64 = -0x2c;
      gVoyageState.unused66 = -0x58;
    }
    else {
      gVoyageState.initState = RESUME_SAVED;
      gMouseRef.v = -1;
      gMouseRef.h = -1;
      gFirePressed = false;
      gSteerDir = 0;
      if (gVoyageState.onLand != 0) {
        mousePt.h = 160;
        mousePt.v = 100;
        GlobalToLocal(&mousePt);
        SetMousePosition(&mousePt);
      }
    }
    gVoyageResume = RESUME_UNDER_WAY;
                    /* gTownAlert > 15: gNationAlertTown[gCurrentCity->nation] = gCurrentCityIndex
                        */
    if (0xf < gTownAlert) {
      gNationAlertTown[(int)(uint)gCurrentCity->nation] = (byte)gCurrentCityIndex;
    }
    gVoyageState.townAlert = gTownAlert;
    if (SBORROW2(gMonth,5) == (long)((ulong)(gMonth - 5) << 0x10) < 0) {
      iVar1 = gMonth + -5;
    }
    else {
      iVar1 = -(gMonth + -5);
    }
    gVoyageState.windStrength = (iVar1 + 1) / 2;
    gVoyageState.mainOfs2 = 0x2788;
    gVoyageState.tileMapOfs = 0x688e;
    gVoyageState.viewY = 0;
    gVoyageState.viewX = 0;
    gAnimsRunning = false;
    for (iVar1 = 0x25; iVar1 < 0x29; iVar1 = iVar1 + 1) {
      LoadResourceNoPurge(RT_MSPR,iVar1);
    }
    LoadResourceNoPurge(RT_MSPR,MSPR_PTYBOAT);
    LoadResourceNoPurge(RT_MSPR,MSPR_MEN46);
    LoadResourceNoPurge(RT_MSPR,MSPR_MEN47);
    SetSpriteClipRect(0,0,319,199);
    SetSceneMode(SCENE_SAILING);
    ResetSprites();
    MapVoyageEngine(&gVoyageState);
    PlaySound(SND_STOP_ALL);
    StopSeaSparkles();
    ShutdownSprites();
    for (iVar1 = 0x25; iVar1 < 0x29; iVar1 = iVar1 + 1) {
      ReleaseResourceById(RT_MSPR,iVar1);
    }
    ReleaseResourceById(RT_MSPR,MSPR_PTYBOAT);
    ReleaseResourceById(RT_MSPR,MSPR_MEN46);
    ReleaseResourceById(RT_MSPR,MSPR_MEN47);
    ClearScreen();
    gPartyLocation = (PartyLocation)gVoyageState.onLand;
    gCurrentCity = (City *)(gEngineA5Base + gVoyageState.cityOfs);
    gTownAlert = gVoyageState.townAlert;
    gNearestTownDist = gVoyageState.nearestTownDist;
    gCurrentCityIndex = (undefined2)(((long)gVoyageState.cityOfs + -0x1eb8) / 0x1c);
    AdvanceDays(gVoyageState.frames / 0x40 + 1,96,80);
    gCityNation = (NationW)gCurrentCity->nation;
    done = VoyageEvent((uint)gEngineResult.code);
  } while (done == 0);
  ShowCursor();
  return;
}


// ===== SetupCoastalBattle @ 0001cc2a

/* Builds the coastal battlefield around the current town in gScreenTiles:
   the approach direction (sign of party - town; for a town attack only one
   axis), a canned coast picked by the land mask of the town's neighbours,
   land cleared, 9-24 clusters of woods and clearings, and the town. Mode 1
   (fort sea battle) stops there; mode 0 (town attack) also places the
   player's units 1-3 from the crew and the defenders 7..4 in gLandUnits.
   [source: voyage.c]
   ---- analysis note:
   Builds the coastal battlefield in gScreenTiles: approach dx/dy = sign(party - town) (land mode:
   horizontal only), coast template gCoastStartPos[mask] -> BuildMapView, land cleared to 'T', 9-24
   woods / swamp clusters, the town ('P'/'Q'). mode 1 (fort sea battle) stops after DrawScreenTiles;
   mode 0 also places player units 1-3 (from gParty.crew) and defenders 7..4 (4 cavalry; a garrison
   when the town has forts) in gLandUnits. Reuses +0x04, +0x34/+0x36, +0x42 as setup scratch.
   Builds the coastal battle screen around the current town (land mask of the 4
   neighbours selects the start position from gCoastStartPos). */

void SetupCoastalBattle(LandBattleBlock *battle,CoastMode mode)

{
  short *psVar1;
  short sVar4;
  Terrain TVar5;
  ulong uVar2;
  ulong uVar3;
  int iVar6;
  uint uVar7;
  LandUnitFlags LVar8;
  int iVar9;
  ushort x;
  ushort y;
  
  InitBattleStruct((EngineBlock *)battle,0,0);
  ClearScreen();
  battle->lastTileSel_mode = mode;
  battle->garrisonX = (uint)gCurrentCity->x;
  battle->garrisonY = (uint)gCurrentCity->y;
  sVar4 = Sign((uint)gParty.x - battle->garrisonX);
  battle->explosion_approachDx = sVar4;
  sVar4 = Sign((uint)gParty.y - battle->garrisonY);
  if ((battle->explosion_approachDx != 0) && (mode == COAST_TOWN_ATTACK)) {
    sVar4 = 0;
  }
  battle->fireButton_approachDy = sVar4;
  uVar7 = 0;
  if ((mode == COAST_TOWN_ATTACK) && (battle->explosion_approachDx == 0)) {
    battle->explosion_approachDx = battle->fireButton_approachDy;
    battle->fireButton_approachDy = 0;
    if (battle->explosion_approachDx < 1) {
      if (battle->explosion_approachDx < 0) {
        uVar7 = 2;
      }
    }
    else {
      uVar7 = 4;
    }
    TVar5 = GetTerrain(battle->garrisonX - 1,battle->garrisonY);
    if (TVar5 == TERRAIN_LAND) {
      uVar7 = uVar7 | 8;
    }
    TVar5 = GetTerrain(battle->garrisonX,battle->garrisonY + 1);
    if (TVar5 == TERRAIN_LAND) {
      uVar7 = uVar7 | 4;
    }
    TVar5 = GetTerrain(battle->garrisonX,battle->garrisonY - 1);
    if (TVar5 == TERRAIN_LAND) {
      uVar7 = uVar7 | 2;
    }
    y = battle->garrisonY;
    x = battle->garrisonX + 1;
  }
  else {
    if (mode == COAST_TOWN_ATTACK) {
      if (battle->explosion_approachDx < 1) {
        if (battle->explosion_approachDx < 0) {
          uVar7 = 2;
        }
      }
      else {
        uVar7 = 4;
      }
      if (battle->fireButton_approachDy < 1) {
        if (battle->fireButton_approachDy < 0) {
          uVar7 = uVar7 | 1;
        }
      }
      else {
        uVar7 = uVar7 | 8;
      }
    }
    TVar5 = GetTerrain(battle->garrisonX,battle->garrisonY + 1);
    if (TVar5 == TERRAIN_LAND) {
      uVar7 = uVar7 | 8;
    }
    TVar5 = GetTerrain(battle->garrisonX + 1,battle->garrisonY);
    if (TVar5 == TERRAIN_LAND) {
      uVar7 = uVar7 | 4;
    }
    TVar5 = GetTerrain(battle->garrisonX - 1,battle->garrisonY);
    if (TVar5 == TERRAIN_LAND) {
      uVar7 = uVar7 | 2;
    }
    y = battle->garrisonY - 1;
    x = battle->garrisonX;
  }
  TVar5 = GetTerrain(x,y);
  if (TVar5 == TERRAIN_LAND) {
    uVar7 = uVar7 | 1;
  }
  battle->scratch = uVar7 << 1;
  (battle->unit).x = (uint)gMainTables.coastStartPos[(int)uVar7].x;
  (battle->unit).y = (uint)gMainTables.coastStartPos[(int)uVar7].y;
  BuildMapView(((battle->unit).x + battle->explosion_approachDx * 4 + -5) * 64,
               ((battle->unit).y + battle->fireButton_approachDy * 4 + -5) * 32);
  for (iVar9 = 0; iVar9 < 1000; iVar9 = iVar9 + 1) {
    if ((char)gScreenTiles[0][iVar9] < 'X') {
      gScreenTiles[0][iVar9] = TILE_LAND_0;
    }
  }
  uVar2 = XbiosRandom();
  for (iVar9 = 0; iVar9 <= (int)(((uint)uVar2 & 0xf) + 8); iVar9 = iVar9 + 1) {
    battle->spread = 6;
    battle->tileBase = TILE_LAND_2;
    uVar3 = XbiosRandom();
    if ((int)((uVar3 & 0xffff) % 3) == 0) {
      battle->tileBase = TILE_LAND_0;
    }
    uVar3 = XbiosRandom();
    battle->cx = (short)((uVar3 & 0xffff) % 40);
    uVar3 = XbiosRandom();
    battle->cy = (int)((uVar3 & 0xffff) % 18) + 3;
    battle->counter = 0;
    while (battle->counter < 0x15) {
      PlaceRandomTerrainTile(battle);
      battle->counter = battle->counter + 1;
    }
  }
  battle->cx = battle->explosion_approachDx * -16 + 20;
  battle->cy = battle->fireButton_approachDy * -8 + 11;
  battle->garrisonX = battle->cx << 5;
  battle->garrisonY = battle->cy << 5;
  battle->spread = (gCurrentCity->citizens100 >> 2) + 3;
  battle->tileBase = TILE_TOWN_0;
  iVar9 = battle->spread;
  iVar6 = battle->spread;
  battle->counter = 0;
  while (battle->counter <= iVar9 * iVar6 >> 1) {
    PlaceRandomTerrainTile(battle);
    battle->counter = battle->counter + 1;
  }
  DrawScreenTiles(0xffff);
  Setcolor(COLOR_WATER_A,6);
  Setcolor(COLOR_WATER_B,6);
  if ((int)mode < 1) {
    battle->cx = (battle->explosion_approachDx * 8 + 20) * 32;
    battle->cy = (battle->fireButton_approachDy * 4 + 10) * 32;
    battle->selectedUnit_crewLeft = gParty.crew;
    battle->tileEffect_defendersLeft =
         (uint)gCurrentCity->villainPresent * 0x80 + (uint)gCurrentCity->soldiers10 * 10 + 5;
    battle->speed_fortsLeft = (uint)gCurrentCity->forts;
    for (iVar9 = 1; iVar9 < 4; iVar9 = iVar9 + 1) {
      BlockMove((void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(iVar9 << 4)),&battle->unit,
                0x10);
      if (iVar9 == 1) {
        iVar6 = battle->selectedUnit_crewLeft + 1;
LAB_0001d064:
        (battle->unit).men = iVar6 >> 1;
      }
      else {
        (battle->unit).men = battle->selectedUnit_crewLeft;
        if ((100 < battle->selectedUnit_crewLeft) && (iVar9 != 3)) {
          iVar6 = battle->selectedUnit_crewLeft;
          goto LAB_0001d064;
        }
      }
      if ((battle->unit).men < 1) {
        (battle->unit).flags = LU_NONE;
        gSpriteX[iVar9] = 0;
      }
      else {
        (battle->unit).flags = LU_PIRATES;
        uVar2 = XbiosRandom();
        (battle->unit).x = (battle->cx + 64) - ((uint)uVar2 & 0x7f);
        uVar2 = XbiosRandom();
        (battle->unit).y = (battle->cy + 32) - ((uint)uVar2 & 0x3f);
        uVar2 = XbiosRandom();
        (battle->unit).muskets = (int)((uVar2 & 0xffff) % 6) + 10;
        (battle->unit).morale = 0x4f;
        battle->selectedUnit_crewLeft = battle->selectedUnit_crewLeft - (battle->unit).men;
      }
      BlockMove(&battle->unit,(void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(iVar9 << 4)),
                0x10);
    }
    for (iVar9 = 7; 3 < iVar9; iVar9 = iVar9 + -1) {
      (battle->unit).men = battle->tileEffect_defendersLeft >> 1;
      if (iVar9 == 4) {
        (battle->unit).men = battle->tileEffect_defendersLeft;
      }
      if ((battle->unit).men < 0x32) {
        (battle->unit).men = battle->tileEffect_defendersLeft;
      }
      if ((battle->unit).men < 1) {
        (battle->unit).flags = LU_NONE;
        gSpriteX[iVar9] = 0;
      }
      else {
        uVar7 = (uint)gDifficulty;
        uVar2 = XbiosRandom();
        (battle->unit).muskets = (uVar7 + 1) * 2 + (int)((uVar2 & 0xffff) % 6);
        LVar8 = LU_INFANTRY;
        if (battle->speed_fortsLeft < 1) {
          if (iVar9 == 4) {
            LVar8 = LU_CAVALRY;
            (battle->unit).muskets = 0;
          }
        }
        else {
          LVar8 = LU_FORT;
          battle->speed_fortsLeft = 0;
          psVar1 = &(battle->unit).men;
          *psVar1 = *psVar1 >> 1;
        }
        (battle->unit).flags = LVar8;
        for (uVar7 = 0; (int)uVar7 < 0x30; uVar7 = uVar7 + 1) {
          iVar6 = (int)((uVar7 & 7) + 1) >> 1;
          if ((uVar7 & 1) != 0) {
            iVar6 = -iVar6;
          }
          (battle->unit).x = battle->garrisonX + iVar6 * 32;
          iVar6 = ((int)uVar7 >> 3) + 1 >> 1;
          if ((uVar7 & 8) != 0) {
            iVar6 = -iVar6;
          }
          (battle->unit).y = battle->garrisonY + iVar6 * 32;
          GetUnitTileEffect(battle);
          if (battle->moved < 1) break;
        }
        (battle->unit).morale = 0x4f;
        battle->tileEffect_defendersLeft = battle->tileEffect_defendersLeft - (battle->unit).men;
      }
      BlockMove(&battle->unit,(void *)((long)&gMoveHistory_gLandUnits[0].x + (long)(iVar9 << 4)),
                0x10);
    }
  }
  return;
}


// ===== PlaceRandomTerrainTile @ 0001d240

/* Drops the cluster's tile at a random spot around its centre (cx, cy),
   on land only; odd counts take the next tile char.
   [source: voyage.c]
   ---- analysis note:
   Named: coastal battle map generation: drops a feature tile at a random spot around a centre */

void PlaceRandomTerrainTile(LandBattleBlock *battle)

{
  ulong uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  
  iVar4 = battle->spread;
  if (battle->spread == 0) {
    iVar2 = 0;
  }
  else {
    uVar1 = XbiosRandom();
    iVar2 = (int)((uVar1 & 0xffff) % (ulong)(uint)battle->spread);
  }
  iVar4 = (battle->cx + iVar2) - (iVar4 >> 1);
  if (iVar4 < 0) {
    iVar4 = 0;
  }
  if (0x27 < iVar4) {
    iVar4 = 0x27;
  }
  iVar2 = battle->spread;
  if (battle->spread == 0) {
    iVar3 = 0;
  }
  else {
    uVar1 = XbiosRandom();
    iVar3 = (int)((uVar1 & 0xffff) % (ulong)(uint)battle->spread);
  }
  iVar2 = battle->cy + (iVar3 - (iVar2 >> 1) >> 1);
  if (iVar2 < 0) {
    iVar2 = 0;
  }
  if (0x15 - battle->lastTileSel_mode < iVar2) {
    iVar2 = 0x15 - battle->lastTileSel_mode;
  }
  if ((char)gScreenTiles[0][iVar4 + iVar2 * 0x28] < 'X') {
    gScreenTiles[0][iVar4 + iVar2 * 0x28] = (char)battle->tileBase + ((byte)battle->counter & 1);
  }
  return;
}


// ===== GetUnitTileEffect @ 0001d302

/* The terrain effect under the work unit (0 clear, 1 cover, 2 swamp,
   3 water) into battle->moved.
   [source: voyage.c]
   ---- analysis note:
   terrain effect of the tile under a ship or land unit: 0 clear, 1 cover, 2 swamp, 3 water
   (gTileEffect) */

void GetUnitTileEffect(LandBattleBlock *battle)

{
  battle->moved =
       (int)(char)gMainTables.tileEffect
                  [(int)((int)(char)gScreenTiles[0]
                                    [((battle->unit).x >> 5) + ((battle->unit).y >> 5) * 0x28] & 0xf
                        )];
  return;
}


// ===== Sign @ 0001d34c

/* -1, 0 or 1.
   [source: voyage.c] */

short Sign(short x)

{
  short sVar1;
  
  if (x < 1) {
    if (x < 0) {
      sVar1 = -1;
    }
    else {
      sVar1 = 0;
    }
  }
  else {
    sVar1 = 1;
  }
  return sVar1;
}


// ===== InitSystem @ 0001d36a

/* Start-up: the tamper check (CRC16 of the protection code), the screen and
   its port, the memory manager, sprites, animation buffer, event queue,
   mouse, critical error handler, sound, drive mode, the title picture and
   the resource file; then a fade to the standard palette.
   [source: system.c]
   ---- analysis note:
   Named: tamper CRC check, screen/port setup, InitMemoryManager, MoreMasters, sprites, anim buffer,
   event queue, mouse, SoundInit, DetectDriveMode, title picture, OpenResFile(0) */

void InitSystem(void)

{
  GrafPort *pGVar1;
  short sVar2;
  short sVar3;
  ushort uVar4;
  
                    /* Tamper check: CRC16(0x1f37a, 275 words, init 0x8005, poly 0x0FFF) must be
                       0x574C, else Pterm(2). */
  uVar4 = CRC16_Args((ushort *)DiskProtectionCheck,protect_code_words,0x8005,0xfff);
  if (uVar4 != 0x574c) {
                    /* WARNING: Subroutine does not return */
    Pterm(2);
  }
  gScreenBits.baseAddr = Physbase();
  pGVar1 = gThePort;
  gScreenBits.rowBytes = 0xa0;
  gScreenBits.bounds.left = 0;
  gScreenBits.bounds.top = 0;
  gScreenBits.bounds.right = 319;
  gScreenBits.bounds.bottom = 199;
  (gThePort->portBits).bounds.bottom = 199;
  sVar3 = gScreenBits.bounds.right;
  (pGVar1->portBits).bounds.top = gScreenBits.bounds.top;
  sVar2 = gScreenBits.bounds.left;
  (pGVar1->portBits).bounds.right = sVar3;
  (pGVar1->portBits).rowBytes = gScreenBits.rowBytes;
  (pGVar1->portBits).bounds.left = sVar2;
  (pGVar1->portBits).baseAddr = gScreenBits.baseAddr;
  sVar3 = gScreenBits.bounds.bottom;
  pGVar1 = gThePort;
  (pGVar1->portRect).right = gScreenBits.bounds.right;
  sVar2 = gScreenBits.bounds.top;
  (pGVar1->portRect).bottom = sVar3;
  (pGVar1->portRect).left = gScreenBits.bounds.left;
  (pGVar1->portRect).top = sVar2;
  gThePort->fgColor = COLOR_BLACK;
  gThePort->bkColor = COLOR_WHITE;
  InitMemoryManager();
  MoreMasters();
  MoreMasters();
  MoreMasters();
  MoreMasters();
  MoreMasters();
  InitSprites();
  InitAnimBuffer();
  InitEventQueue();
  InitMouseDriver((gThePort->portBits).baseAddr,gCursors);
                    /* Setexc(0x101 etv_critic, DiskErrorAlert) (BIOS 5); the old vector ->
                       gOldCriticHandler.
                       Shown as Setexc(...) through the BIOS stub (ApplyGemdosBiosStubs.java). */
  gOldCriticHandler = Setexc(0x101,DiskErrorAlert);
  SoundInit();
  DetectDriveMode();
  ShowTitlePicture();
  gMouseKeysEnabled = 1;
  OpenResFile(RES_FILE_A);
  FillScreenColor((*gSpriteOffscreen)->baseAddr,0xf);
  Setcolor(COLOR_WHITE,0x47);
  DissolveCopy((*gSpriteOffscreen)->baseAddr,gScreenBits.baseAddr,&gScreenBits.bounds);
  Setcolor(COLOR_BLACK,0x47);
  FillScreenColor(gScreenBits.baseAddr,0);
  Setpalette((short *)gStandardPalette);
  StopCurrentSound();
  MakeTune17PlayOnce();
  gThePort->fgColor = COLOR_TEXT;
  gThePort->bkColor = COLOR_BACKGROUND;
  ShowCursor();
  return;
}


// ===== QuitToDesktop @ 0001d53a

/* Shut-down: closes the resource files and the Hall of Fame, asks for disk
   A again in floppy mode, frees the heap, restores the critical error
   handler, removes the mouse driver and the sound, and drains the keyboard.
   [source: system.c]
   ---- analysis note:
   Named: closes resource files, swaps back disk A in floppy mode, frees heap, removes mouse driver
   and sound, Pterm */

void QuitToDesktop(void)

{
  short sVar2;
  int fd;
  long lVar1;
  int i;
  
  CloseResFiles();
  if (0 < gHallOfFameFile) {
    close(gHallOfFameFile);
  }
  sVar2 = IsFloppyMode();
  if (sVar2 != 0) {
    OpenResFileWithDiskPrompt(RES_FILE_BOOT);
    fd = open(gResFileNames[0],OPEN_READ);
    close(fd);
  }
  FreeHeapMemory();
  Setexc(0x101,gOldCriticHandler);
  RemoveMouseDriver();
  SoundShutdown();
  for (i = 0; i < 200; i = i + 1) {
  }
  while( true ) {
    lVar1 = Cconis();
    if (lVar1 == 0) break;
    Cnecin();
    for (i = 0; i < 100; i = i + 1) {
    }
  }
  return;
}


// ===== ClearScreen @ 0001d5ea

/* Fills the screen with colour 0, sets the standard palette and the arrow
   cursor, and stops the town animations.
   [source: system.c]
   ---- analysis note:
   Fills the screen with colour 0, sets the standard palette and the arrow cursor, stops the town
   animations (gAnimsRunning = false). */

void ClearScreen(void)

{
  gAnimsRunning = false;
  HideCursor();
  FillScreenColor(gScreenBits.baseAddr,0);
  Setpalette((short *)gStandardPalette);
  SetCursor(gCursors);
  ShowCursor();
  return;
}


// ===== ShowTitlePicture @ 0001d630

/* The title screen: reads the LZW-packed title from XPIRATES.REZ into the
   sprite offscreen bitmap and unpacks it into a NewPtr block holding the
   palette, the picture (BitMap header + pixels) and an overlay (BitMap
   header + rows). Dissolves the picture onto the screen, waits 45 ticks,
   copies the overlay rows right-aligned into the picture, draws the version
   at (290, 197) and dissolves the overlay rect onto the screen. Any failure
   returns quietly.
   [source: system.c]
   ---- analysis note:
   Title screen at start-up (InitSystem): opens XPIRATES.REZ, seeks to the long at its start, reads
   30,372 bytes of LZW data into the sprite offscreen bitmap and decompresses them into a
   39,000-byte NewPtr block: palette[16], the picture's BitMap header + pixels (copied to the
   offscreen bitmap), then an overlay BitMap header + rows. Flushes events, plays tune 12
   (PlaySelectedSound(TUNE_GROUP_TITLE, 0)), Setpalette (XBIOS 6), dissolves the picture onto the
   screen, waits 45 ticks, VerifyLoaderVectors_A, copies the overlay rows right-aligned into the
   picture (from overlay.bounds.top to row 199), draws gTitleVersion at (290, 197) in colour 7 and
   dissolves the overlay rect onto the screen. Any failure returns quietly. */

void ShowTitlePicture(void)

{
  GrafPort *pGVar1;
  int iVar2;
  int iVar3;
  uchar *dst;
  short sVar4;
  Ptr destPtr;
  uchar *srcPtr;
  long offset;
  short palette [16];
  short fd;
  BitMap overlay;
  BitMap picture;
  GrafPort *savedPort;
  GrafPort port;
  
  iVar2 = open(s_xpirates_rez_000375d6,OPEN_READ);
  if (iVar2 != -1) {
    iVar3 = read(iVar2,(char *)&offset,4);
    if (iVar3 == 4) {
      lseek(iVar2,offset,SEEK_START);
      iVar3 = read(iVar2,(*gSpriteOffscreen)->baseAddr,0x76a4);
      if (iVar3 == 0x76a4) {
        close(iVar2);
        dst = (uchar *)NewPtr(39000);
        if (dst == (uchar *)0x0) {
          return;
        }
        sVar4 = LZW_Decompress((uchar *)(*gSpriteOffscreen)->baseAddr,dst,0x76a4);
        if (sVar4 != 0) {
          DisposePtr((Ptr)dst);
          return;
        }
        BlockMove(dst,palette,0x20);
        BlockMove(dst + 0x20,&picture,0xe);
        iVar2 = ((picture.bounds.bottom + 1) - picture.bounds.top) * picture.rowBytes;
        picture.baseAddr = (*gSpriteOffscreen)->baseAddr;
        BlockMove(dst + 0x2e,picture.baseAddr,(long)iVar2);
        do {
          sVar4 = GetNextEventHotkeys(-1,&gEvent);
        } while (sVar4 != 0);
        PlaySelectedSound(TUNE_GROUP_TITLE,0);
                    /* XBIOS 6 Setpalette(palette) (shown as a call through the XBIOS stub,
                       ApplyXbiosStubs.java). */
        Setpalette(palette);
        DissolveCopy(picture.baseAddr,gScreenBits.baseAddr,&picture.bounds);
        WaitTicks(0x2d);
        VerifyLoaderVectors_A();
        do {
          sVar4 = GetNextEventHotkeys(-1,&gEvent);
        } while (sVar4 != 0);
        BlockMove(dst + (long)iVar2 + 0x2e,&overlay,0xe);
        srcPtr = dst + (long)iVar2 + 0x3c;
        destPtr = picture.baseAddr + ((0xa0 - overlay.rowBytes) + overlay.bounds.top * 0xa0);
                    /* DECOMPILER ARTEFACT: the loop below really counts in D7 (0x1D838 move.w
                       overlay.bounds.top,D7; 0x1D852 addq #1,D7) and never writes
                       overlay.bounds.top; it is NOT incremented. */
        for (; overlay.bounds.top < 200; overlay.bounds.top = overlay.bounds.top + 1) {
          BlockMove(srcPtr,destPtr,(ulong)(uint)overlay.rowBytes);
          destPtr = destPtr + 0xa0;
          srcPtr = srcPtr + (uint)overlay.rowBytes;
        }
        DisposePtr((Ptr)dst);
        pGVar1 = gThePort;
        OpenPort(&port);
        SetPortBits(&picture);
        port.portRect.right = picture.bounds.right;
        port.portRect.bottom = picture.bounds.bottom;
        port.portRect.left = picture.bounds.left;
        port.portRect.top = picture.bounds.top;
        gThePort->fgColor = COLOR_DIM;
        gThePort->bkColor = COLOR_BACKGROUND;
        gThePort->mode = MODE_NORMAL;
        MoveTo(290,197);
        DrawCString(gTitleVersion);
        gThePort = pGVar1;
        ClosePort();
                    /* overlay.bounds is unchanged by the row loop (it counts in D7), so this
                       dissolves the overlay rect 144,123 .. 319,199 with the version text onto the
                       screen (verified in Hatari). */
        DissolveCopy(picture.baseAddr,gScreenBits.baseAddr,&overlay.bounds);
        return;
      }
    }
    close(iVar2);
  }
  return;
}


// ===== ShipTypeName @ 0001d904

/* The CSt#11 name of a ship type: type & 7, but a frigate is called a fast
   galleon before era 4.
   [source: seabtl.c]
   ---- analysis note:
   CSt#11 name index of a ship: type & 7; type 5 (Frigate) is shown as 8 (Fast galleon) before era
   4.
   Game rules, see analysis/game_rules.md */

short ShipTypeName(short type)

{
  byte nameIndex;
  
  nameIndex = (byte)type & 7;
  if ((nameIndex == 5) && (gEra < ERA_1640)) {
    nameIndex = 8;
  }
  return (short)nameIndex;
}


// ===== SeaEncounter @ 0001d93a

/* The "sail ho!" dialogue. Picks the ship met (the town's nation's ships by
   the voyage's alert and the crew; 40% any ship; a mission's pirate; the
   treasure galleon near its town) and its captain; *level is the enemy
   captain's level. Returns 1 to fight, 0 when the player sails on.
   [source: seabtl.c]
   ---- analysis note:
   Sail ho! dialogs (CStr 154/155 sighting, 156 ship type, 157 captain, 158 action menu): picks
   gEncounterShip (nation table by voyage time, crew and town attitude; random ship 40%; mission
   target; treasure galleon near gTreasureFleetTown) and gEncounterCaptain. *level = enemy captain
   level (0..2; 1 for the mission target). Returns 1 to fight, 0 if the player ignores / evades /
   hails peacefully.
   Game rules, see analysis/game_rules.md */

short SeaEncounter(short *level)

{
  Nation8 NVar1;
  Difficulty8 DVar2;
  char *pcVar3;
  Handle format;
  short menuPick;
  ulong uVar4;
  uint uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  NationW index;
  ushort captain;
  ushort pick;
  char word [64];
  Handle text;
  bool missionTarget;
  
  if (gDifficulty < DIFFICULTY_ADVENTURER) {
    if (gNearestTownDist < 0xd) {
      index = gCityNation;
    }
    else {
      index = NATION_UNKNOWN;
    }
    pcVar3 = FormatIndString(word,CSTL_NATION_ADJ,index);
    pcVar3 = pcVar3 + 2;
    format = GetCStr(CSTR_WERE_WATERS_MASTER_REMINDS);
    text = FormatHandle(format,(int)((ulong)pcVar3 >> 0x10),(int)pcVar3);
  }
  else {
    text = (Handle)0x0;
  }
  menuPick = ShowCStrMenuFormatted
                       (16,120,CSTR_SAIL_HO_LOOKOUT_REPORTS,(int)((ulong)text >> 0x10),(int)text);
  if (text != (Handle)0x0) {
    DisposeHandle(text);
  }
  if (menuPick != MENU_IGNORE) {
    uVar5 = (gTownAlert / 6 + gParty.crew / 0x32) - (int)gCurrentCity->attitude;
    if ((int)uVar5 < 1) {
      pick = 0;
    }
    else {
      if (uVar5 == 0) {
        uVar4 = 0;
      }
      else {
        uVar4 = XbiosRandom();
        uVar4 = (uVar4 & 0xffff) % (ulong)uVar5;
      }
      pick = (ushort)(uVar4 / 3);
      if (4 < pick) {
        pick = 4;
      }
    }
    gEncounterShip = gMainTables.nationShips[(int)gCityNation] + (int)pick;
    uVar4 = XbiosRandom();
    if (((uint)((uVar4 & 0xffff) % 10) < 4) || (0xc < gNearestTownDist)) {
      uVar4 = XbiosRandom();
      uVar5 = (uint)((uVar4 & 0xffff) % 0x14);
      gEncounterShip = gMainTables.nationShips[(int)(uVar5 % 4)] + (int)(uVar5 / 4);
    }
    if (((gMission.type == MISSION_PIRATE) && ((int)(char)gMission.targetTown == gCurrentCityIndex))
       && (uVar4 = XbiosRandom(), (uVar4 & 1) == 0)) {
      for (pick = 0; (int)pick < 5; pick = pick + 1) {
        if (gMainTables.nationShips[(int)(char)gMission.nation][(int)pick].nation == NATION_PIRATES)
        {
          gEncounterShip = gMainTables.nationShips[(int)(char)gMission.nation] + (int)pick;
          break;
        }
      }
    }
    if ((gCurrentCityIndex == gTreasureFleetTown) &&
       (uVar4 = XbiosRandom(), (uint)gTownAlert < (uint)((uVar4 & 0xffff) % 0x18))) {
      gEncounterShip = &gMainTables.treasureGalleon;
    }
    ClearScreen();
    uVar5 = ShipTypeName((uint)gEncounterShip->type);
    DrawPicture(152,8,(uVar5 & 0xff) + ANIM_PINNACE2);
    pcVar3 = FormatIndString(word,CSTL_SHIP_TYPES_ARTICLE,uVar5 & 0xff);
    pick = ShowCStrMenuFormatted
                     (8,128,CSTR_SHE_LOOKS_LIKE_CAPTAIN,(int)((ulong)pcVar3 >> 0x10),(int)pcVar3);
    gCityNation = (NationW)gEncounterShip->nation;
    if (((gMission.type == MISSION_PIRATE) && ((int)(char)gMission.targetTown == gCurrentCityIndex))
       && (gCityNation == NATION_PIRATES)) {
      missionTarget = true;
    }
    else {
      missionTarget = false;
    }
    gEncounterCaptain = 0;
    *level = 0;
    if ((missionTarget) || ((5 < gEncounterShip->quality && (gReputation[(int)gCityNation] < '\0')))
       ) {
      if (missionTarget) {
        *level = 1;
        gEncounterCaptain = (ushort)(char)gMission.pirate;
        captain = gEncounterCaptain;
      }
      else {
        do {
          uVar4 = XbiosRandom();
          if (gCityNation == NATION_PIRATES) {
            NVar1 = gCurrentCity->nation;
          }
          else {
            NVar1 = gEncounterShip->nation;
          }
          captain = (uint)NVar1 * 0x20 + ((uint)uVar4 & 0x1f);
        } while (captain == 0);
        gEncounterCaptain = captain;
        if (gCityNation == NATION_PIRATES) {
          text = (Handle)0x0;
        }
        else {
          text = GetCStr(CSTR_HUNTER);
        }
        *level = (short)((ulong)(long)(int)(captain & 7) / 3);
      }
      gWrapWidth = 112;
      uVar6 = (undefined2)((ulong)text >> 0x10);
      uVar7 = SUB42(text,0);
      pcVar3 = FormatIndString(word,CSTL_FAME_WORDS,*level);
      ShowCStrWindowFormatted
                (4,16,CSTR_ARRGH_ITS_PIRATE_HES,(int)((ulong)pcVar3 >> 0x10),(int)pcVar3,uVar6,uVar7
                 ,captain);
      pick = 0;
    }
    if (pick != MENU_SAIL_AWAY) {
      Setcolor(COLOR_FLAG,gNationFlagColors[(int)gCityNation]);
      pcVar3 = FormatIndString(word,CSTL_NATION_ADJ,gCityNation);
      menuPick = ShowCStrMenuFormatted
                           (4,112,CSTR_SHES_FLYING_COLORS_CAPTAIN,(int)((ulong)(pcVar3 + 2) >> 0x10)
                            ,(int)(pcVar3 + 2));
      DVar2 = gDifficulty;
      if (((menuPick != 0) && (gEncounterCaptain != 0)) &&
         (uVar4 = XbiosRandom(), (uint)((uVar4 & 0xffff) % 3) < (uint)DVar2)) {
        ShowCStrWindow(16,16,CSTR_HES_OVERTAKING_US_CAPTAIN);
        WaitClickToContinue(96,176);
        return 1;
      }
      if (menuPick != MENU_EVADE) {
        if ((menuPick != MENU_HAIL) || (gReputation[(int)gCityNation] < -3)) {
          gCurrentCity->attitude = gCurrentCity->attitude - (gNearestTownDist < 7);
          return 1;
        }
        gLastEncounterDay = gDay + gYearsInEra * 0x168;
        ShowShipsLog(LOG_PAGE_NEWS);
      }
    }
  }
  return 0;
}


// ===== CaptureShip @ 0001de5a

/* A ship taken: the plunder menu (keep her, or sink her), the fame, the
   reputation and the nearest town's prosperity, what her captain knows,
   the loot (gold, food, goods, second cargo and guns) for TradeScreen, and
   sailors who wish to join.
   [source: seabtl.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void CaptureShip(short type,short damage,short guns)

{
  byte bVar1;
  byte bVar2;
  int iVar3;
  Handle ppcVar4;
  short sVar6;
  ulong uVar5;
  uint uVar7;
  CaptainInfoChoice info;
  uint capacity;
  int i;
  uint uVar8;
  CaptainId *prisoner;
  undefined2 uVar9;
  ushort uVar10;
  ulong *den;
  ulong tmp32;
  short prices [5];
  ushort amounts [5];
  char shipWord [64];
  Handle text;
  Ship newShip;
  Ship savedSpare;
  
  ClearScreen();
  if (gEncounterCaptain == 0) {
    text = (Handle)0x0;
  }
  else {
    uVar10 = gEncounterCaptain;
    ppcVar4 = GetCStr(CSTR_FMT_NAME_AND);
    text = FormatHandle(ppcVar4,uVar10);
  }
  sVar6 = ShipTypeName(type);
  FormatIndString(shipWord,CSTL_SHIP_TYPES,sVar6);
  if (('@' < shipWord[0]) && (shipWord[0] < '[')) {
    shipWord[0] = shipWord[0] + ' ';
  }
  LoadResourceNoPurge(RT_CSTR,CSTR_CAPTAIN_WEVE_CAPTURED_GUN);
  DrawPicture(88,88,ANIM_PLUNDER);
  uVar5 = XbiosRandom();
  PlaySelectedSound(TUNE_GROUP_GOOD_NEWS,(uint)uVar5 & 7);
  sVar6 = ShowCStrMenuFormatted
                    (16,8,CSTR_CAPTAIN_WEVE_CAPTURED_GUN,(int)((ulong)text >> 0x10),(int)text,guns,
                     (int)((ulong)shipWord >> 0x10),(int)shipWord,type * 0x14 + 0x14,
                     ((((uint)gParty.fleetPoints * 10 - (uint)(gParty.cannon >> 1)) -
                      (uint)gParty.foodTons) - (uint)gParty.goodsTons) - (uint)gParty.cargo2Tons);
  if (text != (Handle)0x0) {
    DisposeHandle(text);
  }
  savedSpare = gParty.spareShip;
  if (sVar6 == 0) {
    newShip = SUB21(type,0);
    if (gParty.shipCount < 8) {
      uVar7 = (uint)gParty.shipCount;
      gParty.shipCount = gParty.shipCount + 1;
    }
    else {
      gParty.spareShip = (Ship)((byte)newShip | (byte)damage & 0xf0);
      gParty.shipCount = gParty.shipCount + 1;
      ppcVar4 = BuildShipListText(&gParty,CSTR_DO_NOT_ENOUGH_LIEUTENANTS);
      uVar7 = ShowMenuHandle(2,16,ppcVar4);
      if (ppcVar4 != (Handle)0x0) {
        DisposeHandle(ppcVar4);
      }
      gParty.fleetPoints = gParty.fleetPoints - (gParty.ships[(int)uVar7].type * '\x02' + '\x02');
      gParty.shipCount = gParty.shipCount - 1;
    }
    gParty.spareShip = savedSpare;
    gParty.ships[(int)uVar7] = newShip;
    if (0x1f < damage) {
      gParty.ships[(int)uVar7] = (Ship)((byte)damage & 0xf0 | (byte)gParty.ships[(int)uVar7]);
    }
    gParty.fleetPoints = (char)newShip * '\x02' + '\x02' + gParty.fleetPoints;
    if (gParty.crew < uVar7 * 8) {
      gParty.crew = uVar7 << 3;
    }
  }
  gAnimsRunning = true;
  gFame = gFame + 1;
  if (gCityNation != NATION_PIRATES) {
    ApplyRepChange(-1);
  }
  if (gNearestTownDist < type + 5U) {
    if (gCurrentCity->prosperity < 0xb) {
      gCurrentCity->prosperity = 0;
    }
    else {
      gCurrentCity->prosperity = gCurrentCity->prosperity - 10;
    }
    InquireAboutVillains(INFORMANT_CREWMEN,gCurrentCityIndex);
  }
  if (gEncounterCaptain != 0) {
    if ((gEncounterCaptain & 0x80) == 0) {
      if ((gCityNation & NATION_HOLLAND) == NATION_SPAIN) {
        info = ShowCStrMenuFormatted(32,32,CSTR_I_INFORMATION_WHICH_MAY,gEncounterCaptain);
        switch(info) {
        case MENU_ASK_FLEET:
          ShowTreasureFleet();
          break;
        case MENU_ASK_TRAIN:
          ShowSilverTrain();
          break;
        case MENU_RANSOM:
          for (i = 0; i < 8; i = i + 1) {
            prisoner = gPrisoners + i;
            if (prisoner->rank == 0 &&
                (prisoner->name == 0 && (prisoner->nation == 0 && prisoner->pirate == 0))) {
              gPrisoners[i] =
                   (CaptainId)
                   ((byte)gEncounterCaptain | (byte)((gCityNation & NATION_PIRATES) << 5));
              break;
            }
          }
        }
      }
    }
    else {
      MissionReached();
    }
  }
  gParty.morale = (5 < gEncounterShip->quality) + '\x01' + gParty.morale;
  tmp32 = vrmul((ulong)gCurrentCity->prosperity + 0x40 >> 4,(ulong)gEncounterShip->gold);
  if (tmp32 == 0) {
    amounts[0] = 0;
  }
  else {
    den = &tmp32;
    uVar5 = XbiosRandom();
    uVar5 = vlrem(uVar5 & 0xffff,den);
    amounts[0] = (ushort)uVar5;
  }
  bVar1 = gEncounterShip->crew;
  if (gEncounterShip->crew == 0) {
    i = 0;
  }
  else {
    bVar2 = gEncounterShip->crew;
    uVar5 = XbiosRandom();
    i = (int)((uVar5 & 0xffff) % (ulong)bVar2);
  }
  amounts[1] = (uint)bVar1 + i;
  uVar5 = XbiosRandom();
  tmp32 = uVar5 & 0xffff;
  uVar9 = 0;
  uVar7 = (uint)gEncounterShip->cargo;
  uVar5 = vlmul(uVar5 & 0xffff,&tmp32);
  uVar5 = vrmul(uVar5 >> 0x10,CONCAT22(uVar9,uVar7));
  amounts[2] = (ushort)(uVar5 >> 0x10);
  uVar5 = XbiosRandom();
  tmp32 = uVar5 & 0xffff;
  uVar9 = 0;
  uVar7 = (uint)gEncounterShip->cargo;
  uVar5 = vlmul(uVar5 & 0xffff,&tmp32);
  uVar5 = vrmul(uVar5 >> 0x10,CONCAT22(uVar9,uVar7));
  amounts[3] = (ushort)(uVar5 >> 0x10);
  amounts[4] = guns / 2;
  for (i = (guns / 2) / 2 + amounts[3] + amounts[2] + amounts[1]; type * 0x14 + 0x14 < i; i = i + -1
      ) {
    iVar3 = i % 3 + 1;
    if (0 < (int)amounts[iVar3]) {
      amounts[iVar3] = amounts[iVar3] - 1;
    }
  }
  for (i = 0; i < 5; i = i + 1) {
    prices[i] = 0;
  }
  TradeScreen(TRADE_LEAVE,amounts,prices);
  if (((long)(gFame + 5) * (long)(int)(uint)gEncounterShip->crew & 0xffffU) / 10 == 0) {
    uVar7 = 0;
  }
  else {
    bVar1 = gEncounterShip->crew;
    i = (int)gFame;
    uVar5 = XbiosRandom();
    uVar7 = (uint)((uVar5 & 0xffff) % (((long)(i + 5) * (long)(int)(uint)bVar1 & 0xffffU) / 10));
  }
  capacity = 0;
  for (uVar8 = 0; uVar8 < gParty.shipCount; uVar8 = uVar8 + 1) {
    capacity = (gParty.ships[(int)uVar8].type + 2) * 0x20 + capacity;
  }
  if (((1 < uVar7) && (uVar7 + gParty.crew <= capacity)) &&
     (sVar6 = ShowCStrMenuFormatted(16,128,CSTR_CAPTAIN_SAILORS_WISH_JOIN,uVar7), sVar6 == 0)) {
    gParty.crew = uVar7 + gParty.crew;
  }
  StopCurrentSound();
  return;
}


// ===== SeaBattle @ 0001e424

/* A sea battle at sea (fort 0) or against a fort (fort 1): sets up the
   engine's block and the screen, runs SeaBattleStep until
   SeaBattleStatusMessage gives an outcome, and deals with it (boarding, the
   enemy striking, fleeing, sunset, a ship sunk). Returns 1 after a contact
   or the enemy striking, else 0.
   [source: seabtl.c]
   ---- analysis note:
   Sea battle at sea (fort 0) or against a fort (fort 1). Sets up the block (InitBattleStruct(block,
   3 gunnery, level); +0x10 wind direction, +0x1A wind strength, +0x44 fort, +0x46 town, +0x98 enemy
   ship, +0x9C table 0xF8D2), runs SeaBattleStep until SeaBattleStatusMessage gives an outcome: 5
   close contact (boarding at sea), 6 out of range, 8 sunset / aground, 9 enemy strikes (capture at
   sea), -1 own flagship sunk, -2 enemy sunk. Returns 1 after outcome 5 or 9, else 0.
   Game rules, see analysis/game_rules.md */

short SeaBattle(SeaBattleBlock *battle,short fort,short wind,short level)

{
  uint shipName;
  short won;
  int i;
  char shipWord [32];
  Point windPos;
  Point msgPos;
  Point enemyPos;
  byte logType;
  byte enemyName;
  SeaEvent outcome;
  CStrId shipOrMsg;
  short result;
  
  gVisitFlags = VF_NONE;
  HideCursor();
  if (fort == 0) {
    for (i = 0; i < 1000; i = i + 1) {
      gScreenTiles[0][i] = TILE_SEA_0;
    }
    DrawScreenTiles(0xffff);
  }
  else {
    SetupCoastalBattle((LandBattleBlock *)battle,COAST_FORT_BATTLE);
  }
  gThePort->fgColor = COLOR_BLACK;
  gThePort->bkColor = COLOR_WHITE;
  InitBattleStruct((EngineBlock *)battle,SKILL_GUNNERY,(long)level);
  battle->windDir = gVoyageState.windDir;
  battle->windStrength = wind;
  battle->fort = fort;
  battle->cityOfs = (int)gCurrentCity + -0x7d1c;
  battle->enemyShipOfs = (int)gEncounterShip + -0x7d1c;
  battle->panelOfs = -0x72e;
  battle->tileMapOfs = 0x688e;
  SetSceneMode(SCENE_SEA_BATTLE);
  gAnimsRunning = false;
  for (i = 0x16; i < 0x1a; i = i + 1) {
    LoadResourceNoPurge(RT_MSPR,i);
  }
  LoadResourceNoPurge(RT_MSPR,MSPR_CANNON);
  for (i = 0x1d; i < 0x21; i = i + 1) {
    LoadResourceNoPurge(RT_MSPR,i);
  }
  LoadResourceNoPurge(RT_MSPR,MSPR_FORT);
  PreloadResource(RT_CSTL,CSTL_SEA_BATTLE_LABELS);
  PreloadResource(RT_CSTL,CSTL_SHIP_TYPES);
  PreloadResource(RT_CSTL,CSTL_SHIP_DAMAGE);
  PreloadResource(RT_CSTL,CSTL_WIND_STRENGTH);
  DrawSeaBattlePanel(&windPos,&enemyPos,&msgPos,fort);
  SetSpriteClipRect(0,0,319,147);
  ResetSprites();
  InitSeaSparkles(0x12);
  Setcolor(COLOR_ENEMY_FLAG,gNationFlagColors[(int)gCityNation]);
  DrawWindInfo(windPos.h,windPos.v,battle->windStrength,battle->windDir / 0x10);
  outcome = SEA_NONE;
  gThePort->mode = MODE_OPAQUE;
  gMouseKeysEnabled = 0;
  while (outcome == SEA_NONE) {
    SeaBattleStep(battle);
    outcome = SeaBattleStatusMessage((uint)gEngineResult.code,battle,windPos,enemyPos,msgPos);
  }
  gMouseKeysEnabled = 1;
  gThePort->mode = MODE_NORMAL;
  StopSeaSparkles();
  ShutdownSprites();
  for (i = 0x16; i < 0x1a; i = i + 1) {
    ReleaseResourceById(RT_MSPR,i);
  }
  ReleaseResourceById(RT_MSPR,MSPR_CANNON);
  for (i = 0x1d; i < 0x21; i = i + 1) {
    ReleaseResourceById(RT_MSPR,i);
  }
  ReleaseResourceById(RT_MSPR,MSPR_FORT);
  shipName = ShipTypeName((uint)gEncounterShip->type);
  logType = 6;
  result = 0;
  ClearScreen();
  gThePort->fgColor = COLOR_TEXT;
  gThePort->bkColor = COLOR_BACKGROUND;
  ShowCursor();
  switch(outcome) {
  case SEA_CONTACT:
    if ((fort == 0) && (won = Boarding(battle), won != 0)) {
LAB_0001e9a2:
      CaptureShip(battle->enemyType,battle->enemyDamage,battle->enemyGuns + 1U & 0xfffe);
      logType = 4;
    }
    else {
      gTownAlert = gTownAlert + 0x10;
      gFame = gFame + -2;
    }
    goto LAB_0001e9d0;
  case SEA_OUT_OF_RANGE:
    i = (int)gMoveHistory_gLandUnits[0].x._0_1_;
    if (i != -1) {
      FormatIndString(shipWord,CSTL_SHIP_TYPES,gParty.ships[i].type);
      if (('@' < shipWord[0]) && (shipWord[0] < '[')) {
        shipWord[0] = shipWord[0] + ' ';
      }
      ShowCStrWindowFormatted
                (8,112,CSTR_FLEE_BATTLE_UNDAMAGED_ENEMY,(int)((ulong)shipWord >> 0x10),(int)shipWord
                );
      WaitClickToContinue(96,160);
      RemoveShip(i,0,fort);
      break;
    }
    shipOrMsg = CSTR_SHIP_SAILS_OUT_RANGE;
    if (fort == 0) {
      if (battle->aiStance == 2) {
        shipOrMsg = CSTR_USING_FULL_SAILS_SKILLFUL;
      }
    }
    else {
      shipOrMsg = CSTR_ACCURATE_SALVO_CANNON_FIRE;
    }
    gWrapWidth = 144;
    goto LAB_0001e916;
  case SEA_SUNSET:
    if (fort == 0) {
      shipOrMsg = CSTR_AFTER_LONG_CHASE_SUN;
    }
    else {
      shipOrMsg = CSTR_BEACH_SHIP_FAR_FROM;
    }
LAB_0001e916:
    ShowCStrWindow(8,112,shipOrMsg);
    WaitClickToContinue(96,160);
    break;
  case SEA_STRIKES:
    DrawPicture(152,8,(shipName & 0xff) + ANIM_PINNACE2);
    Setcolor(COLOR_FLAG,0x777);
    ShowCStrWindow(8,136,CSTR_APPROACH_ENEMY_SHIP_WHITE);
    WaitClickToContinue(96,176);
    if (fort == 0) goto LAB_0001e9a2;
LAB_0001e9d0:
    result = 1;
    break;
  case SEA_ENEMY_SUNK:
    DrawPicture(152,8,ANIM_SINKING);
    ShowCStrWindow(8,136,CSTR_ENEMY_SHIP_CATCHES_FIRE);
    WaitClickToContinue(96,160);
    if (gCurrentCity->prosperity < 0xb) {
      gCurrentCity->prosperity = 0;
    }
    else {
      gCurrentCity->prosperity = gCurrentCity->prosperity - 10;
    }
    break;
  case SEA_PLAYER_SUNK:
    DrawPicture(152,8,ANIM_SINKING);
    ShowCStrWindow(8,136,CSTR_SHIP_HOLED_DOZEN_PLACES);
    WaitClickToContinue(96,160);
    RemoveShip(0,0,fort);
    gWounds = gWounds + 1;
  }
  if (fort == 0) {
    AddLogEntry((uint)logType,(shipName & 0xff) + (uint)gEncounterShip->nation * 0x10);
  }
  if (gNearestTownDist < 0xc) {
    gTownAlert = gNearestTownDist * -2 + 0x18 + gTownAlert;
  }
  SetSceneMode(SCENE_SAILING);
  return result;
}


// ===== DrawSeaBattlePanel @ 0001ea36

/* The panel below the sea view: both ship types (or the fort), "guns, men"
   and the other labels; works out where SeaBattleStep draws the numbers.
   windPos, msgPos and textPos are where the wind line and the two message
   lines go.
   [source: seabtl.c]
   ---- analysis note:
   Named: bottom panel: both ship types (CSt# 11 or Fort), "guns, men", CSt# 0x8a labels */

void DrawSeaBattlePanel(Point *playerPos,Point *enemyPos,Point *msgPos,short fort)

{
  short sVar2;
  char *pcVar1;
  char str [32];
  Rect rect;
  
  rect.left = 0;
  rect.top = 147;
  rect.right = 319;
  rect.bottom = 199;
  FillRectColor(&rect,gThePort->bkColor);
  DrawWindowFrame(&rect,0);
  SetPt(playerPos,160,160);
  sVar2 = ShipTypeName((int)(char)gParty.ships[0]);
  FormatIndString(str,CSTL_SHIP_TYPES,sVar2);
  MoveTo(14,168);
  DrawCString(str);
  if (fort == 0) {
    sVar2 = ShipTypeName((uint)gEncounterShip->type);
  }
  else {
    sVar2 = 9;
  }
  FormatIndString(str,CSTL_SHIP_TYPES,sVar2);
  MoveTo(166,168);
  DrawCString(str);
  FormatIndString(str,CSTL_SEA_BATTLE_LABELS,LABEL_GUNS_MEN);
  MoveTo(14,176);
  DrawCString(str);
  MoveTo(166,176);
  DrawCString(str);
  pcVar1 = strchr(str,L',');
  sVar2 = TextWidth(str,0,((int)pcVar1 - (int)str) + 2);
  gSeaPanelLayout.playerCrewX = sVar2 + 14;
  gSeaPanelLayout.enemyCrewX = sVar2 + 166;
  sVar2 = CharWidth(0x30);
  gSeaPanelLayout.playerSpeedX = sVar2 * -2 + 130;
  gSeaPanelLayout.enemySpeedX = sVar2 * -2 + 282;
  FormatIndString(str,CSTL_SEA_BATTLE_LABELS,LABEL_NO_DAMAGE);
  MoveTo(14,184);
  DrawCString(str);
  MoveTo(166,184);
  DrawCString(str);
  FormatIndString(str,CSTL_SEA_BATTLE_LABELS,LABEL_GUNS_LOADED);
  MoveTo(14,192);
  DrawCString(str);
  if (fort == 0) {
    FormatIndString(str,CSTL_SEA_BATTLE_LABELS,LABEL_BATTLE_SAILS);
    MoveTo(166,192);
    DrawCString(str);
  }
  SetPt(enemyPos,14,192);
  SetPt(msgPos,166,192);
  return;
}


// ===== DrawShipDamage @ 0001ecb8

/* The damage lines (CSt#23: sail damage, lost a mast, hull leaking) of both
   ships. Returns -1 when the player's flagship sinks, -2 when the enemy
   does, else 0.
   [source: seabtl.c]
   ---- analysis note:
   Named: damage lines CSt# 0x17 (Sail damage / Lost a mast / Hull leaking) for both ships
   Returns -1 if the player's damage level (damage / 16 - 1) is >= 4 (sunk), else -2 if the enemy's
   is, else 0 (SeaBattleStatusMessage event 7 passes it on as the outcome). */

SeaEvent DrawShipDamage(short playerDamage,short enemyDamage,short h1,short v1,short h2,short v2)

{
  int iVar1;
  SeaEvent SVar2;
  int iVar3;
  Rect rect;
  char text [32];
  short level;
  
  iVar1 = playerDamage / 0x10 + -1;
  if (-1 < iVar1) {
    if (iVar1 < 2) {
      iVar3 = iVar1;
    }
    else {
      iVar3 = 2;
    }
    FormatIndString(text,CSTL_SHIP_DAMAGE,iVar3);
    MoveTo(h1,v1 + -8);
    rect.left = h1;
    rect.right = 160;
    rect.top = v1 + -14;
    rect.bottom = v1 + -7;
    FillRectColor(&rect,gThePort->bkColor);
    DrawCString(text);
  }
  if (iVar1 < 4) {
    iVar1 = enemyDamage / 0x10 + -1;
    if (-1 < iVar1) {
      if (iVar1 < 2) {
        iVar3 = iVar1;
      }
      else {
        iVar3 = 2;
      }
      FormatIndString(text,CSTL_SHIP_DAMAGE,iVar3);
      MoveTo(h2,v2 + -8);
      rect.left = h2;
      rect.right = 305;
      rect.top = v2 + -14;
      rect.bottom = v2 + -7;
      FillRectColor(&rect,gThePort->bkColor);
      DrawCString(text);
    }
    if (iVar1 < 4) {
      SVar2 = SEA_NONE;
    }
    else {
      SVar2 = SEA_ENEMY_SUNK;
    }
  }
  else {
    SVar2 = SEA_PLAYER_SUNK;
  }
  return SVar2;
}


// ===== DrawWindInfo @ 0001edfc

/* "%s winds from the %s" (CSt#21 strength, CSt#22 direction) centred on
   pos, and the wind indicator.
   [source: seabtl.c]
   ---- analysis note:
   Named: "%s winds from the %s" (CSt# 0x15 strength, CSt# 0x16 direction) and the wind sprite */

void DrawWindInfo(short centerX,short y,short strength,short direction)

{
  char *format;
  Handle strengthText;
  char *pcVar1;
  Handle directionText;
  int iVar2;
  short width1;
  short width2;
  undefined2 uVar3;
  undefined2 uVar4;
  Rect rect;
  char word [16];
  char fmt [112];
  
  rect.left = 20;
  rect.right = 300;
  rect.top = y + -7;
  rect.bottom = y + 1;
  FillRectColor(&rect,gThePort->bkColor);
  FormatIndString(word,CSTL_WIND_STRENGTH,strength);
  if (('`' < word[0]) && (word[0] < '{')) {
    word[0] = word[0] + -0x20;
  }
  pcVar1 = word;
  format = FormatIndString(fmt,CSTL_SEA_BATTLE_LABELS,LABEL_WINDS);
  strengthText = FormatCString(format,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1);
  pcVar1 = FormatIndString(word,CSTL_COMPASS_POINTS,direction);
  uVar3 = (undefined2)((ulong)pcVar1 >> 0x10);
  uVar4 = SUB42(pcVar1,0);
  pcVar1 = FormatIndString(fmt,CSTL_SEA_BATTLE_LABELS,LABEL_FROM);
  directionText = FormatCString(pcVar1,uVar3,uVar4);
  HLock(strengthText);
  HLock(directionText);
  iVar2 = strlen(*strengthText);
  width1 = TextWidth(*strengthText,0,iVar2);
  iVar2 = strlen(*directionText);
  width2 = TextWidth(*directionText,0,iVar2);
  MoveTo(centerX - (width2 + width1 + 4) / 2,y);
  gThePort->fgColor = COLOR_BLUE;
  DrawCString(*strengthText);
  DisposeHandle(strengthText);
  DrawCString(sWindSpace);
  DrawCString(*directionText);
  gThePort->fgColor = COLOR_BLACK;
  DisposeHandle(directionText);
  DrawWindIndicator(direction);
  return;
}


// ===== SeaBattleStatusMessage @ 0001efb2

/* Shows what the engine reported (CSt#138: reloading, guns loaded, battle
   or full sails, the damage, the wind) and passes an outcome on: the
   damage check's, or the event itself when the battle ends.
   [source: seabtl.c]
   ---- analysis note:
   Named: shows a CSt# 0x8a status (Reloading, Guns loaded, Battle sails, Full sails, ...) or
   damage/wind info by code */

SeaEvent SeaBattleStatusMessage
                   (SeaEvent event,SeaBattleBlock *battle,Point windPos,Point msgPos,Point textPos)

{
  short index;
  short sVar1;
  Rect clearRect;
  char label [256];
  SeaEvent result;
  
  result = SEA_NONE;
  clearRect.left = msgPos.h;
  clearRect.right = 160;
  clearRect.top = msgPos.v + -6;
  clearRect.bottom = msgPos.v + 2;
  sVar1 = textPos.h;
  switch(event) {
  case SEA_FIRED:
    sVar1 = LABEL_RELOADING;
    break;
  case SEA_GUNS_LOADED:
    sVar1 = LABEL_GUNS_LOADED;
    break;
  case SEA_NOT_SHOWN:
    goto switchD_0001eff4_caseD_3;
  case SEA_WIND:
    DrawWindInfo(windPos.h,windPos.v,battle->windStrength,battle->windDir / 0x10);
    goto switchD_0001eff4_caseD_3;
  default:
    result = event;
    goto switchD_0001eff4_caseD_3;
  case SEA_NUMBERS:
    result = DrawShipDamage(battle->playerDamage,battle->enemyDamage,msgPos.h,msgPos.v,sVar1,
                            textPos.v);
    goto switchD_0001eff4_caseD_3;
  case SEA_SAILS_CHANGING:
    if (battle->playerSails == 1) {
      sVar1 = LABEL_LOWERING_SAIL;
    }
    else {
      sVar1 = LABEL_RAISING_SAIL;
    }
    break;
  case SEA_SAILS_SET:
    if (battle->playerSails == 1) {
      sVar1 = LABEL_FULL_SAILS;
    }
    else {
      sVar1 = LABEL_BATTLE_SAILS;
    }
    break;
  case SEA_ENEMY_SAILS:
    if (battle->enemySails == 1) {
      index = LABEL_FULL_SAILS;
    }
    else {
      index = LABEL_BATTLE_SAILS;
    }
    FormatIndString(label,CSTL_SEA_BATTLE_LABELS,index);
    MoveTo(sVar1,textPos.v);
    clearRect.right = sVar1 + 130;
    clearRect.left = sVar1;
    goto LAB_0001f01c;
  }
  FormatIndString(label,CSTL_SEA_BATTLE_LABELS,sVar1);
  MoveTo(msgPos.h,msgPos.v);
LAB_0001f01c:
  FillRectColor(&clearRect,gThePort->bkColor);
  DrawCString(label);
switchD_0001eff4_caseD_3:
  return result;
}


// ===== Boarding @ 0001f118

/* Boarding: the fight on deck between the crews, set up from the battle's
   damage. Returns Melee's result (1 won).
   [source: seabtl.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short Boarding(SeaBattleBlock *block)

{
  FightResult won;
  MeleeRecord rec;
  char captainName [64];
  ushort opponent;
  
  DrawPicture(48,40,ANIM_BOARDING);
  if (gEncounterCaptain == 0) {
    FormatIndString(captainName,CSTL_SEA_BATTLE_LABELS,LABEL_ENEMY_CAPTAIN);
  }
  else {
    FormatCaptainName(gEncounterCaptain,captainName);
  }
  ShowCStrWindowFormatted(24,0,CSTR_TWO_SHIPS_CRASH_TOGETHER,captainName);
  WaitClickToContinue(96,160);
  rec.menE = block->enemyCrew;
  rec.moraleE = (uint)gEncounterShip->quality - block->enemyDamage / 0x10;
  rec.menP = gParty.crew - block->crewElsewhere;
  rec.moraleP = 7 - block->playerDamage / 0x10;
  if (gEncounterCaptain == 0) {
    rec.nation = gEncounterShip->nation;
    opponent = 4;
  }
  else {
    rec.nation = NATION_NONE;
    opponent = gEncounterCaptain;
  }
  rec.opponent = (byte)opponent;
  if ((gEncounterCaptain & 0x80) == 0) {
    rec.skill = (byte)((ulong)(long)(int)(gEncounterCaptain & 7) / 3);
  }
  else {
    rec.skill = 1;
  }
  rec.mode = MELEE_CREW;
  won = Melee(ANIM_DECK,&rec);
  return won;
}


// ===== StartSeaBattle @ 0001f23e

/* Starts a sea battle: with more than one ship the player picks the
   flagship; the wind's strength is random. A null block means a local one.
   Has no return statement: the original discards SeaBattle's result with
   (void), which leaves it in d0 sign-extended (the single ext.w after the
   call), and the callers use that d0 as the battle's outcome.
   [source: seabtl.c]
   ---- analysis note:
   Sea-battle entry: with more than one ship the player picks the flagship (CStr 159, swapped into
   ships[0]); wind strength = rnd(3); returns SeaBattle(block, fort, wind, level) (block NULL -> a
   local 0xA0 block). fort: 0 at sea (boarding possible), 1 against a fort.
   Game rules, see analysis/game_rules.md */

short StartSeaBattle(SeaBattleBlock *battle,short fort,short level)

{
  ulong uVar1;
  uint cannonCount;
  Handle h;
  char *pcVar2;
  short picked;
  short sVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  SeaBattleBlock localBlock;
  char windWord [8];
  ushort cannonReady;
  short men;
  short windStrength;
  short oldFlagship;
  short flagship;
  int menReady;
  Ship swap;
  
  uVar1 = XbiosRandom();
  sVar3 = (short)((uVar1 & 0xffff) % 3);
  if (1 < gParty.shipCount) {
    menReady = gParty.crew + (uint)gParty.shipCount * -8 + 8;
    if ((uint)gParty.cannon < (uint)(menReady / 4)) {
      cannonCount = (uint)gParty.cannon;
    }
    else {
      cannonCount = menReady / 4;
    }
    h = BuildShipListText(&gParty,0);
    uVar4 = (undefined2)((ulong)h >> 0x10);
    uVar5 = SUB42(h,0);
    pcVar2 = FormatIndString(windWord,CSTL_WIND_STRENGTH,sVar3);
    picked = ShowCStrMenuFormatted
                       (24,24,CSTR_WE_MEN_CANNON_READY,menReady,cannonCount,
                        (int)((ulong)pcVar2 >> 0x10),(int)pcVar2,uVar4,uVar5);
    DisposeHandle(h);
    swap = gParty.ships[picked];
    gParty.ships[picked] = gParty.ships[0];
    gParty.ships[0] = swap;
  }
  if (battle == (SeaBattleBlock *)0x0) {
    battle = &localBlock;
  }
  sVar3 = SeaBattle(battle,fort,sVar3,level);
  return (int)(char)sVar3;
}


// ===== CRC16_Args @ 0001f360

/* CRC16_Args(ptr, nWords, init, poly): stack wrapper around CRC16_Words (0x1f51a). */

ushort CRC16_Args(ushort *data,ushort nWords,ushort init,ushort poly)

{
  ushort uVar1;
  
  uVar1 = CRC16_Words(data,nWords,init,poly);
  return uVar1;
}


// ===== DiskProtectionCheck @ 0001f37a

/* Key-disk check on track 79, side 0, drive A.
   1. Malloc 0x1200; write 'HLS ' into the last long of each of 9 sector slots.
   2. Floprd sectors 1-9. Fails (-16) if any sector holds $A1A1 + $FE/$FB (raw address
      marks) or a slot still ends in 'HLS ' (sector not read).
   3. Floprd sector 247 -> buf+0, 245 -> buf+0x400, 246 -> buf+0x600; each must be OK or
      E_CRC (-4). 247 is a sector-in-sector holding sector 9's ID and data; 246 wraps past
      the index hole. Both read with CRC errors on the original.
   4. Copy sector 9 to buf+0x200. key = CRC16(1f37a..1f59f, init=trace.hi, poly=trace.lo),
      result = CRC16(buf, 841 words, init=trace.lo, poly=key). 0x3E0F with the original disk
      and the loader's trace vector 's! S'.
   Returns the result to (return address + 16), so 16 bytes after the call are a decoy. */

long DiskProtectionCheck(void)

{
  short *psVar1;
  short *psVar2;
  undefined2 extraout_D0u;
  ushort *words;
  long lVar3;
  ushort poly;
  ushort uVar4;
  int iVar5;
  int iVar6;
  char cVar7;
  ushort *puVar8;
  long extraout_A1;
  ushort *puVar9;
  short (*pasVar10) [2];
  bool bVar11;
  
                    /* SMC target: overwritten with $4ED0 by 0x28806 after the disk check */
  words = Malloc(0x1200);
  if (words == (ushort *)0x0) {
    lVar3 = -0x107;
  }
  else {
    FillSectorSentinels(words);
    bVar11 = false;
    lVar3 = Floprd_Track79(words,1,9,0);
    if (bVar11) {
      iVar6 = 8;
      puVar8 = words;
      do {
        iVar5 = 0xff;
LAB_0001f3b4:
        do {
          do {
            puVar9 = puVar8;
            puVar8 = puVar9 + 1;
            if (*puVar9 != 0xa1a1) {
              iVar5 = iVar5 + -1;
              if (iVar5 != -1) goto LAB_0001f3b4;
            }
            if (*puVar9 != 0xa1a1) goto LAB_0001f3e0;
            cVar7 = *(char *)((long)puVar9 + 3);
          } while ((*(char *)puVar8 != -0x5f) &&
                  (cVar7 = *(char *)puVar8, *(char *)(extraout_A1 + -3) != -0x5f));
          if ((cVar7 == -2) || (cVar7 == -5)) goto LAB_0001f468;
          iVar5 = iVar5 + -1;
        } while (-1 < iVar5);
LAB_0001f3e0:
      } while ((*(long *)(puVar9 + -1) != 0x484c5320) && (iVar6 = iVar6 + -1, iVar6 != -1));
      if (*(long *)(puVar9 + -1) == 0x484c5320) {
LAB_0001f468:
        lVar3 = -0x10;
      }
      else {
        pasVar10 = diskcheck_extra_sectors;
        iVar6 = 2;
        do {
          psVar2 = *pasVar10;
          psVar1 = *pasVar10;
          pasVar10 = pasVar10 + 1;
          bVar11 = false;
          lVar3 = Floprd_Track79((void *)((long)words + (long)*psVar1),psVar2[1],1,0);
          if (!bVar11) {
            bVar11 = (int)lVar3 == -4;
          }
        } while ((bVar11) && (iVar6 = iVar6 + -1, iVar6 != -1));
        if (bVar11) {
          iVar6 = 0x7f;
          puVar8 = words + 0x800;
          puVar9 = words + 0x100;
          do {
            *(undefined4 *)puVar9 = *(undefined4 *)puVar8;
            iVar6 = iVar6 + -1;
            puVar8 = puVar8 + 2;
            puVar9 = puVar9 + 2;
          } while (iVar6 != -1);
          SaveTraceVector();
          uVar4 = saved_trace_vector[1];
          poly = CRC16_Words((ushort *)DiskProtectionCheck,protect_code_words,saved_trace_vector[0],
                             saved_trace_vector[1]);
          uVar4 = CRC16_Words(words,0x349,uVar4,poly);
          lVar3 = CONCAT22(extraout_D0u,uVar4);
        }
      }
    }
    Mfree(words);
  }
  return lVar3;
}


// ===== SaveTraceVector @ 0001f47a

/* Supervisor (SupexecRestOfCaller): saves vector 0x24 (trace) into the code area. */

void SaveTraceVector(void)

{
  SupexecRestOfCaller();
  saved_trace_vector[0] = gVectors.trace._0_2_;
  saved_trace_vector[1] = gVectors.trace._2_2_;
  return;
}


// ===== FillSectorSentinels @ 0001f48c

/* Writes 'HLS ' at buf + 0x1FC + n * 0x200, n = 0..8. */

void FillSectorSentinels(void *buf)

{
  int iVar1;
  undefined4 *puVar2;
  
  iVar1 = 8;
  do {
    puVar2 = (undefined4 *)((long)buf + 0x1fc);
    buf = (void *)((long)buf + 0x200);
    *puVar2 = 0x484c5320;
    iVar1 = iVar1 + -1;
  } while (iVar1 != -1);
  return;
}


// ===== Floprd_Track79 @ 0001f4a2

/* XBIOS Floprd(buf, 0, dev, sector, 79, 0, count); result in D0 (flags set). */

long Floprd_Track79(void *buf,short sector,short count,short dev)

{
  undefined2 extraout_D0u;
  short sVar1;
  
  sVar1 = Floprd(buf,0,dev,sector,0x4f,0,count);
  return CONCAT22(extraout_D0u,sVar1);
}


// ===== VerifyLoaderVectors_A @ 0001f4c2

/* Supervisor. CRC-16 over 13 vectors ($10,$80,$8C..$B0,$BC) with init/poly = hi/lo word of the
   TRACE vector ($24). Expect $64A5 -- matches only the junk values set by PIRATES.PRG
   (trace = 's! S'|1 = $73212053). Mismatch: fill RAM from $800 with $4ED0 (JMP (A0)) forever. */

void VerifyLoaderVectors_A(void)

{
  int iVar1;
  ushort uVar2;
  void **ppvVar4;
  void **ppvVar3;
  undefined2 *puVar5;
  void **ppvVar6;
  void *vecs [13];
  
  SupexecRestOfCaller();
  vecs[0] = gVectors.illegalInstruction;
  vecs[1] = gVectors.trap0;
  iVar1 = 9;
  ppvVar3 = vecs + 2;
  ppvVar6 = &gVectors.trap3;
  do {
    ppvVar4 = ppvVar3 + 1;
    *ppvVar3 = *ppvVar6;
    iVar1 = iVar1 + -1;
    ppvVar3 = ppvVar4;
    ppvVar6 = ppvVar6 + 1;
  } while (iVar1 != -1);
  *ppvVar4 = gVectors.trap15;
  uVar2 = CRC16_Words((ushort *)vecs,0x1a,gVectors.trace._0_2_,gVectors.trace._2_2_);
  if (uVar2 == 0x64a5) {
    return;
  }
  puVar5 = (undefined2 *)&gLowMem0800;
  do {
    *puVar5 = 0x4ed0;
    puVar5 = puVar5 + 1;
  } while( true );
}


// ===== CRC16_Words @ 0001f51a

/* CRC-16, MSB first, over count words. */

ushort CRC16_Words(ushort *words,short count,ushort init,ushort poly)

{
  uint uVar1;
  bool bVar2;
  ushort uVar3;
  int iVar4;
  int iVar5;
  
  iVar5 = count + -1;
  do {
    uVar3 = *words;
    iVar4 = 0xf;
    do {
      bVar2 = (int)uVar3 < 0;
      uVar3 = uVar3 << 1;
      uVar1 = (uint)bVar2 << 0xf ^ init;
      init = init << 1;
      if ((int)uVar1 < 0) {
        init = poly ^ init;
      }
      iVar4 = iVar4 + -1;
    } while (iVar4 != -1);
    iVar5 = iVar5 + -1;
    words = words + 1;
  } while (iVar5 != -1);
  return init;
}


// ===== VerifyLoaderVectors_B @ 0001f538

/* Supervisor. CRC-16 over all 14 junk vectors (incl. trace), init $0110 poly $0064, expect $B52C.
   Only matches after ClearTraceVector has zeroed $24 (i.e. after the disk check passed).
   Mismatch: fill RAM from $800 with $4ED0 forever. */

void VerifyLoaderVectors_B(void)

{
  int iVar1;
  ushort uVar2;
  void **ppvVar4;
  void **ppvVar3;
  undefined2 *puVar5;
  void **ppvVar6;
  void *vecs [14];
  
  SupexecRestOfCaller();
  vecs[0] = gVectors.illegalInstruction;
  vecs[1] = gVectors.trace;
  vecs[2] = gVectors.trap0;
  iVar1 = 9;
  ppvVar3 = vecs + 3;
  ppvVar6 = &gVectors.trap3;
  do {
    ppvVar4 = ppvVar3 + 1;
    *ppvVar3 = *ppvVar6;
    iVar1 = iVar1 + -1;
    ppvVar3 = ppvVar4;
    ppvVar6 = ppvVar6 + 1;
  } while (iVar1 != -1);
  *ppvVar4 = gVectors.trap15;
  uVar2 = CRC16_Words((ushort *)vecs,0x1c,0x110,100);
  if (uVar2 == 0xb52c) {
    return;
  }
  puVar5 = (undefined2 *)&gLowMem0800;
  do {
    *puVar5 = 0x4ed0;
    puVar5 = puVar5 + 1;
  } while( true );
}


// ===== SupexecRestOfCaller @ 0001f592

/* BSR here = the rest of the caller runs in supervisor mode (XBIOS Supexec of the return
   address). */

void SupexecRestOfCaller(void)

{
  void *in_stack_00000000;
  
  Supexec(in_stack_00000000);
  return;
}


// ===== InitNewCareerRandomState @ 0001f5a8

/* Random state of a new career: reputations -16, towns known at random by
   difficulty, the towns' runtime fields cleared, and a random treasure fleet
   schedule entry for the intro quiz. Returns the intro set-up.
   [source: quiz.c]
   ---- analysis note:
   Named: reputations -16, random "known" city flags by difficulty, clears city runtime fields,
   picks a random schedule entry (returned for the intro quiz) */

short InitNewCareerRandomState(void)

{
  Difficulty8 DVar1;
  ulong uVar2;
  int i;
  City *city;
  ushort slot;
  
  for (i = 0; i < 4; i = i + 1) {
    gReputation[i] = gReputation[i] + -0x10;
  }
  city = gCityData.cities;
  for (i = 0; DVar1 = gDifficulty, i < gCityData.cityCount; i = i + 1) {
    uVar2 = XbiosRandom();
    if ((uint)DVar1 < ((uint)uVar2 & 3) + 1) {
      city->flags = city->flags | CITY_KNOWN;
    }
    city->attitude = 0;
    city->villainPresent = 0;
    uVar2 = XbiosRandom();
    city->daughter = (DaughterFlags8)uVar2 & 0xf;
    city = city + 1;
  }
  uVar2 = XbiosRandom();
  slot = (ushort)((uVar2 & 0xffff) % 0x1d);
  if (0xd < slot) {
    slot = slot + 2;
  }
  gQuizIndex = (byte)slot;
  gMoveHistory_gLandUnits[0].x._0_1_ =
       gCityData.treasureFleetRoute[(int)slot] + ((byte)slot & 0x10) * '\x04';
  return (int)gMoveHistory_gLandUnits[0].x._0_1_;
}


// ===== LoadMapData @ 0001f66e

/* Loads Font 16 (map tiles) to gMapTiles, Data 1 to gFencingMoves and Data 4
   (the 40 x 25 block grid) to gMapBlockGrid once, and Data 3 (256 blocks of
   8 rows, 2 bits per point) to gMapBlocks every time; then stamps terrain 0
   (town) at every town's map point.
   [source: quiz.c]
   ---- analysis note:
   Loads Font 16 (map tiles) -> gMapTiles, Data 1 -> 0x3A078, Data 4 (40x25 block grid)
   -> gMapBlockGrid, Data 3 (256 blocks x 8 rows, 2 bits per point) -> gMapBlocks; then stamps
   terrain 0 (town) at every city position. */

void LoadMapData(void)

{
  Handle ppcVar1;
  Size SVar2;
  int iVar3;
  long lVar4;
  
  if (gMapDataLoaded == 0) {
    gMapDataLoaded = 1;
    ppcVar1 = GetResource(RT_FONT,FONT_MAP_TILES);
    if (*ppcVar1 == (Ptr)0x0) {
      LoadResource(ppcVar1);
    }
    SVar2 = GetHandleSize(ppcVar1);
    BlockMove(*ppcVar1,gMapTiles,SVar2);
    ReleaseResource(ppcVar1);
    ppcVar1 = GetResource(RT_DATA,DATA_FENCING_MOVES);
    if (*ppcVar1 == (Ptr)0x0) {
      LoadResource(ppcVar1);
    }
    SVar2 = GetHandleSize(ppcVar1);
    BlockMove(*ppcVar1,&gFencingMoves,SVar2);
    ReleaseResource(ppcVar1);
    ppcVar1 = GetResource(RT_DATA,DATA_MAP_BLOCK_GRID);
    if (*ppcVar1 == (Ptr)0x0) {
      LoadResource(ppcVar1);
    }
    SVar2 = GetHandleSize(ppcVar1);
    BlockMove(*ppcVar1,gMapBlockGrid,SVar2);
    ReleaseResource(ppcVar1);
  }
  ppcVar1 = GetResource(RT_DATA,DATA_MAP_BLOCKS);
  if (*ppcVar1 == (Ptr)0x0) {
    LoadResource(ppcVar1);
  }
  SVar2 = GetHandleSize(ppcVar1);
  BlockMove(*ppcVar1,gMapBlocks,SVar2);
  if (gMemSizeClass == MEM_SMALL) {
    ReleaseResource(ppcVar1);
  }
  else {
    HUnlock(ppcVar1);
    HPurge(ppcVar1);
  }
  lVar4 = 0x39bd4;
  for (iVar3 = 0; iVar3 < gTownCount; iVar3 = iVar3 + 1) {
    gMapBlocks[0]
    [(uint)gMapBlockGrid[0]
           [(uint)(*(byte *)(lVar4 + 2) >> 3) * 0x28 + (uint)(*(byte *)(lVar4 + 1) >> 2)] * 8 +
     (*(byte *)(lVar4 + 2) & 7)] =
         (byte)(0xff3f >> ((*(byte *)(lVar4 + 1) & 3) << 1)) &
         gMapBlocks[0]
         [(uint)gMapBlockGrid[0]
                [(uint)(*(byte *)(lVar4 + 2) >> 3) * 0x28 + (uint)(*(byte *)(lVar4 + 1) >> 2)] * 8 +
          (*(byte *)(lVar4 + 2) & 7)];
    lVar4 = lVar4 + 0x1c;
  }
  return;
}


// ===== CheckQuizAnswer @ 0001f894

/* The intro quiz result. Right (the set-up matches the answer derived from
   the schedule): reputations +16 unless this is a loaded game, and an easy
   intro fight; wrong: hardest difficulty, no cannon, 80 gold, 8 wounds and a
   hard fight.
   [source: quiz.c]
   ---- analysis note:
   Intro quiz result: right (the setup matches the answer derived from the schedule): reputations
   +16
   unless gGameFlags & 2, bonus {100, 0x20, 0x14, 0x10}; wrong: gDifficulty = 4, no cannon, 80 gold,
   gWounds = 8, bonus {10, 0x10, 200, 0x20}; then bytes {3, 5, 0, 0xFF} at bonus + 8. */

void CheckQuizAnswer(short *bonus)

{
  short sVar1;
  int iVar2;
  short correct;
  ushort slot;
  
  VerifyLoaderVectors_B();
  for (slot = (ushort)gQuizIndex;
      gCityData.treasureFleetRoute[(int)slot] ==
      *(byte *)((long)&gAnimFrameCount + (long)(int)slot + 1); slot = slot - 1) {
  }
  iVar2 = (slot & 0xf) + (gEra & 1) * -2;
  correct = iVar2 + 6;
  if ((slot & 0x10) == 0) {
    correct = iVar2 + 0x12;
  }
  if (gSetupId - 6 == correct % 0x18) {
    if ((gGameFlags & GF_LOADED_GAME) != GF_NONE) goto LAB_0001f9ac;
    for (iVar2 = 0; iVar2 < 4; iVar2 = iVar2 + 1) {
      gReputation[iVar2] = gReputation[iVar2] + '\x10';
    }
    *bonus = 100;
    bonus[1] = 0x20;
    bonus[2] = 0x14;
    sVar1 = 0x10;
  }
  else {
    gDifficulty = DIFFICULTY_DUELIST;
    gParty.cannon = 0;
    gParty.gold10 = 8;
    gWounds = 8;
    *bonus = 10;
    bonus[1] = 0x10;
    bonus[2] = 200;
    sVar1 = 0x20;
  }
  bonus[3] = sVar1;
LAB_0001f9ac:
  *(undefined1 *)(bonus + 4) = 3;
  *(undefined1 *)((long)bonus + 9) = 5;
  *(undefined1 *)(bonus + 5) = 0;
  *(undefined1 *)((long)bonus + 0xb) = 0xff;
  return;
}


// ===== TakeSunSight @ 0001f9d8

/* The sun sight screen: the picture, a box with the latitude caption (and
   the dead-reckoning longitude at the lowest difficulty), the sprites, the
   sun sight itself, and one day passes.
   [source: sunsight.c]
   ---- analysis note:
   Named: latitude reading screen (CStr 0x5f, apprentice hint CStr 0x60), MSpr
   0x12/0x13/0x1c/0x2c/0x2d, runs SunSightLoop, AdvanceDays 1 */

void TakeSunSight(void)

{
  Handle lat;
  int latLen;
  short sVar2;
  int iVar3;
  Handle format;
  short maxWidth;
  char *pcVar1;
  double dVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  short boxHeight;
  short lonLen;
  short lonWidth;
  Rect box;
  char *lonText;
  char *latText;
  Handle lonHandle;
  Handle latHandle;
  char *latStr;
  
  lonWidth = 0;
  HideCursor();
  ClearScreen();
  DrawPicture(83,20,ANIM_SUNSIGHT);
  SetSpriteClipRect(88,25,232,99);
  lat = GetCStr(CSTR_LATITUDE_N);
  HLock(lat);
  latStr = *lat;
  latLen = strlen(latStr);
  sVar2 = TextWidth(latStr,0,latLen);
  boxHeight = 0x1c;
  if (gDifficulty == DIFFICULTY_APPRENTICE) {
    uVar5 = 3;
    uVar6 = 0x1e44;
    dVar4 = ducvt((uint)gParty.x);
    dVar4 = dlmul(dVar4,(double *)CONCAT22(uVar5,uVar6));
    dVar4 = drsub(2.507604272519892e+18,dVar4);
    iVar3 = idcvt(dVar4);
    format = GetCStr(CSTR_DEAD_RECKONING_LONGITUDE_W);
    lonHandle = FormatHandle(format,iVar3);
    HLock(lonHandle);
    lonText = *lonHandle;
    lonLen = strlen(lonText);
    lonWidth = TextWidth(lonText,0,lonLen);
    boxHeight = 0x24;
  }
  if (lonWidth < sVar2) {
    maxWidth = sVar2;
  }
  else {
    maxWidth = lonWidth;
  }
  box.left = 159 - (maxWidth + 20) / 2;
  box.right = box.left + maxWidth + 20;
  box.top = 158;
  box.bottom = boxHeight + 158;
  FillRectColor(&box,gThePort->bkColor);
  DrawWindowFrame(&box,9);
  iVar3 = 0x9f - sVar2 / 2;
  MoveTo(iVar3,176);
  DrawText(gThePort,latStr,latLen);
  if (gDifficulty == DIFFICULTY_APPRENTICE) {
    MoveTo(159 - lonWidth / 2,184);
    DrawText(gThePort,lonText,lonLen);
    DisposeHandle(lonHandle);
  }
  pcVar1 = strchr(latStr,0x30);
  sVar2 = TextWidth(latStr,0,(int)pcVar1 - (int)latStr);
  HUnlock(lat);
  LoadResourceNoPurge(RT_MSPR,MSPR_GAUGE);
  LoadResourceNoPurge(RT_MSPR,MSPR_POLE);
  LoadResourceNoPurge(RT_MSPR,MSPR_SUN);
  LoadResourceNoPurge(RT_MSPR,MSPR_CLOUD0);
  LoadResourceNoPurge(RT_MSPR,MSPR_CLOUD1);
  InitBattleStruct((EngineBlock *)0x0,0,0);
  ResetSprites();
  gThePort->mode = MODE_OPAQUE;
  SetSceneMode(SCENE_SUNSIGHT);
  SunSightLoop(iVar3 + sVar2,176);
  SetSceneMode(SCENE_SAILING);
  gThePort->mode = MODE_NORMAL;
  ShutdownSprites();
  ReleaseResourceById(RT_MSPR,MSPR_GAUGE);
  ReleaseResourceById(RT_MSPR,MSPR_POLE);
  ReleaseResourceById(RT_MSPR,MSPR_SUN);
  ReleaseResourceById(RT_MSPR,MSPR_CLOUD0);
  ReleaseResourceById(RT_MSPR,MSPR_CLOUD1);
  do {
    sVar2 = WaitMouseUp();
  } while (sVar2 != 0);
  AdvanceDays(1,224,64);
  ShowCursor();
  return;
}


// ===== SunSightLoop @ 0001fdba

/* The sun sight: the sun rises and sets over 1024 frames while the player
   steers the gauge; the latitude reading at (x, y) follows the gauge's
   height above the horizon. Clouds drift by. Ends on fire.
   [source: sunsight.c]
   ---- analysis note:
   Named: sun-sight mini game: moves the sextant with the steering input and shows the latitude
   reading */

void SunSightLoop(short x,short y)

{
  ulong sunRand;
  ulong uVar1;
  int horizonRand;
  short sVar2;
  Point input;
  int cloudStep;
  uint partyY;
  undefined4 unaff_D6;
  int iVar3;
  Point steer;
  short cloudX [8];
  short sunPhase;
  ushort latBase;
  short frame;
  short gaugeY;
  short gaugeX;
  short horizonY;
  short sunX0;
  int horizon;
  
  sunRand = XbiosRandom();
  uVar1 = XbiosRandom();
  horizonRand = (int)((uVar1 & 0xffff) % 0xc);
  horizon = horizonRand + 0x46;
  gaugeX = 140;
  gaugeY = 130;
  frame = 0;
  partyY = (uint)gParty.y;
  gSpriteFrame[0] = MSPR_GAUGE;
  gSpriteFrame[1] = MSPR_POLE;
  gSpriteFrame[7] = MSPR_SUN;
  gSpriteY[1] = 0x6b;
  for (iVar3 = 2; iVar3 < 7; iVar3 = iVar3 + 1) {
    cloudX[iVar3] = 0;
    gSpriteFrame[iVar3] = ((byte)iVar3 & 1) + MSPR_CLOUD0;
  }
  do {
    gSpriteX[7] = (int)((sunRand & 0xffff) % 0x1e) + 0x8e + (frame + -0x1ff >> 3);
    sVar2 = CosMul(frame + -0x1ff >> 4,0x80);
    gSpriteY[7] = (horizonRand + 0xc6) - sVar2;
    input = GetSteeringInput(STEER_MODE_MOUSE_POS,(short)((ulong)unaff_D6 >> 0x10));
    steer.h = input.h;
    gaugeX = steer.h + gaugeX;
    if (gaugeX < 110) {
      gaugeX = 110;
    }
    if (238 < gaugeX) {
      gaugeX = 238;
    }
    steer.v = input.v;
    gaugeY = steer.v + gaugeY;
    if (gaugeY < 116) {
      gaugeY = 116;
    }
    if (137 < gaugeY) {
      gaugeY = 137;
    }
    gSpriteX[0] = gaugeX;
    gSpriteX[1] = gaugeX + 1;
    gSpriteY[0] = gaugeY + -0x1e;
    MoveTo(x,y);
    iVar3 = (partyY * -4 + 0x5ca) / 0x31 + (horizon - gaugeY) + 0x2f;
    if (iVar3 < 0) {
      iVar3 = 0;
    }
    DrawNumberPadded(iVar3,2);
    for (iVar3 = 2; iVar3 < 7; iVar3 = iVar3 + 1) {
      if (cloudX[iVar3] < 1) {
        uVar1 = XbiosRandom();
        cloudX[iVar3] = (short)((uVar1 & 0xffff) % 0x41);
        uVar1 = XbiosRandom();
        gSpriteY[iVar3] = horizon + (int)((uVar1 & 0xffff) % 0x1e);
      }
      else {
        if (iVar3 < 5) {
          cloudStep = 1;
        }
        else {
          cloudStep = 2;
        }
        cloudX[iVar3] = cloudStep + cloudX[iVar3];
        gSpriteX[iVar3] = cloudX[iVar3];
        if (0x15e < cloudX[iVar3]) {
          cloudX[iVar3] = 0;
        }
      }
    }
    AnimateSprites();
  } while ((frame + 1 < 0x401) && (frame = frame + 1, gFirePressed == false));
  return;
}


// ===== CopyBitsClipped @ 00020044

/* CopyBits of the smaller of the two rectangles.
   [source: sprite.c]
   ---- analysis note:
   Named: CopyBits of the smaller of two rects */

void CopyBitsClipped(BitMap *src,BitMap *dst,Rect *srcRect,Rect *dstRect,short mode,long maskRgn)

{
  int iVar1;
  int iVar2;
  int width;
  int height;
  
  iVar1 = srcRect->right - srcRect->left;
  iVar2 = srcRect->bottom - srcRect->top;
  width = dstRect->right - dstRect->left;
  height = dstRect->bottom - dstRect->top;
  if (iVar1 < width) {
    width = iVar1;
  }
  if (iVar2 < height) {
    height = iVar2;
  }
  if ((width != 0) && (height != 0)) {
    CopyBits(src,srcRect->left,srcRect->top,dst,dstRect->left,dstRect->top,width,height);
  }
  return;
}


// ===== DrawSpriteMasked @ 000200c2

/* Draws image through mask into dst at where, clipped to gSpriteClip.
   [source: sprite.c]
   ---- analysis note:
   Named: draws a sprite with its mask into a bitmap, clipped to 0x3760a */

void DrawSpriteMasked(BitMap *image,BitMap *mask,BitMap *dst,Point *where,short xorMode)

{
  DrawMaskedBitmap(dst->baseAddr,where->h,where->v,(ushort *)image->baseAddr,
                   (image->bounds).right - (image->bounds).left,
                   (image->bounds).bottom - (image->bounds).top,(ushort *)mask->baseAddr,
                   &gSpriteClip,xorMode);
  return;
}


// ===== InitSprites @ 00020128

/* Allocates the offscreen bitmap and the background buffers once
   (72 bytes for the small sprites 0-7, 512 for 8-15), then copies the
   screen into the offscreen bitmap.
   [source: sprite.c]
   ---- analysis note:
   Named: allocates the 320x200 offscreen bitmap and the 16 sprite save buffers once, then copies
   the screen into it */

void InitSprites(void)

{
  Ptr pcVar1;
  int iVar2;
  Sprite *pSVar3;
  
  if (gSpritesAllocated == 0) {
    gSpritesAllocated = 1;
    gSpriteOffscreen = NewBitmap(320,200);
    HLock((Handle)gSpriteOffscreen);
    pSVar3 = gSprites;
    for (iVar2 = 0; iVar2 < 8; iVar2 = iVar2 + 1) {
      pcVar1 = NewPtr(0x48);
      (pSVar3->save).baseAddr = pcVar1;
      pSVar3 = pSVar3 + 1;
    }
    for (; iVar2 < 0x10; iVar2 = iVar2 + 1) {
      pcVar1 = NewPtr(0x200);
      (pSVar3->save).baseAddr = pcVar1;
      pSVar3 = pSVar3 + 1;
    }
  }
  CopyScreenToOffscreen();
  return;
}


// ===== CopyScreenToOffscreen @ 000201b8

/* Copies the screen into the offscreen bitmap.
   [source: sprite.c]
   ---- analysis note:
   Named: copies the screen into the offscreen bitmap */

void CopyScreenToOffscreen(void)

{
  if (gSpriteOffscreen != (BitMap **)0x0) {
    CopyScreen((gThePort->portBits).baseAddr,(*gSpriteOffscreen)->baseAddr);
  }
  return;
}


// ===== SpriteShutdownNop @ 000201e2

/* Left over from the Mac sprite library.
   [source: sprite.c]
   ---- analysis note:
   Empty function (link/unlk/rts) called once from ShutdownSprites; a stub left from the Mac sprite
   library. */

void SpriteShutdownNop(void)

{
  return;
}


// ===== EraseSprites @ 000201ea

/* Restores the backgrounds of all drawn sprites in the offscreen bitmap.
   [source: sprite.c]
   ---- analysis note:
   Named: restores the saved backgrounds of all drawn sprites in the offscreen bitmap */

void EraseSprites(void)

{
  int i;
  Sprite *spr;
  
  if (gSpriteOffscreen != (BitMap **)0x0) {
    spr = gSprites;
    for (i = 0; i < 0x10; i = i + 1) {
      if (((spr->flags & SPR_LOADED) != 0) && ((spr->flags & SPR_DRAWN) != 0)) {
        CopyBitsClipped(&spr->save,*gSpriteOffscreen,&(spr->save).bounds,&spr->dest,1,0);
        spr->flags = spr->flags & ~SPR_DRAWN;
        spr->flags = spr->flags & ~SPR_DIRTY;
        spr->flags = spr->flags | SPR_DIRTY;
      }
      spr = spr + 1;
    }
  }
  return;
}


// ===== SpriteSetImage @ 00020258

/* Loads 'MSpr' id into spr unless it already has an image: image and mask
   bitmaps, the hotspot from the resource's bounds.
   [source: sprite.c]
   ---- analysis note:
   Loads 'MSpr' id into s unless it is already loaded: image / mask BitMaps, hotspot = MSpr bounds
   top-left. Returns 1 if loaded, 0 otherwise.
   Named: loads MSpr id into a sprite slot (frame size, data pointers) */

void SpriteSetImage(Sprite *s,MSprId id)

{
  MSprResource *pMVar1;
  short sVar2;
  MSprResource **ppMVar3;
  
  if ((s->flags & SPR_LOADED) == 0) {
    ppMVar3 = (MSprResource **)GetResource(RT_MSPR,id);
    s->res = ppMVar3;
    if (ppMVar3 != (MSprResource **)0x0) {
      HLock((Handle)s->res);
      (s->image).baseAddr = (Ptr)(*s->res)->pixels;
      (s->image).rowBytes = ((*s->res)->header).rowBytes;
      pMVar1 = *s->res;
      sVar2 = (pMVar1->header).bounds.bottom;
      (s->image).bounds.right = (pMVar1->header).bounds.right;
      (s->image).bounds.bottom = sVar2;
      sVar2 = (pMVar1->header).bounds.top;
      (s->image).bounds.left = (pMVar1->header).bounds.left;
      (s->image).bounds.top = sVar2;
      (s->hotspot).h = (s->image).bounds.left;
      (s->hotspot).v = (s->image).bounds.top;
      (s->image).bounds.left = 0;
      (s->image).bounds.top = 0;
      (s->mask).baseAddr =
           (s->image).baseAddr +
           ((s->image).bounds.bottom - (s->image).bounds.top) * (s->image).rowBytes;
      sVar2 = (s->image).bounds.bottom;
      (s->mask).bounds.right = (s->image).bounds.right;
      (s->mask).bounds.bottom = sVar2;
      sVar2 = (s->image).bounds.top;
      (s->mask).bounds.left = (s->image).bounds.left;
      (s->mask).bounds.top = sVar2;
      (s->mask).rowBytes = (s->image).rowBytes;
      (s->save).rowBytes = (s->image).rowBytes;
      sVar2 = (s->image).bounds.bottom;
      (s->save).bounds.right = (s->image).bounds.right;
      (s->save).bounds.bottom = sVar2;
      sVar2 = (s->image).bounds.top;
      (s->save).bounds.left = (s->image).bounds.left;
      (s->save).bounds.top = sVar2;
      s->flags = s->flags & ~SPR_VISIBLE;
      s->flags = s->flags | SPR_VISIBLE;
      s->flags = s->flags & ~SPR_LOADED;
      s->flags = s->flags | SPR_LOADED;
    }
  }
  return;
}


// ===== SpriteRelease @ 00020330

/* Frees the slot of a loaded sprite that is not drawn.
   [source: sprite.c]
   ---- analysis note:
   Named: clears a sprite slot's flags */

void SpriteRelease(Sprite *s)

{
  if (((s->flags & SPR_LOADED) != 0) && ((s->flags & SPR_DRAWN) == 0)) {
    s->flags = s->flags & ~SPR_DIRTY;
    s->flags = s->flags;
    s->flags = s->flags & ~SPR_VISIBLE;
    s->flags = s->flags;
    s->flags = s->flags & ~SPR_LOADED;
    s->flags = s->flags;
  }
  return;
}


// ===== SpriteSetPosition @ 00020372

/* Moves spr to (h, v) (its hotspot there), clips it to gSpriteClip and
   adds the new rectangle to the area to be copied to the screen.
   [source: sprite.c]
   ---- analysis note:
   Named: positions a sprite (with hotspot) and clips its rect to 0x3760a */

void SpriteSetPosition(Sprite *s,short h,short v)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  short sVar7;
  
  iVar1 = (s->image).bounds.right;
  iVar2 = (s->image).bounds.left;
  iVar3 = (s->image).bounds.bottom;
  iVar4 = (s->image).bounds.top;
  iVar5 = (s->hotspot).h + h;
  iVar6 = (s->hotspot).v + v;
  (s->dest).left = iVar5;
  (s->dest).right = (iVar1 - iVar2) + iVar5;
  (s->dest).top = iVar6;
  (s->dest).bottom = (iVar3 - iVar4) + iVar6;
  sVar7 = (s->dest).bottom;
  (s->drawRect).right = (s->dest).right;
  (s->drawRect).bottom = sVar7;
  sVar7 = (s->dest).top;
  (s->drawRect).left = (s->dest).left;
  (s->drawRect).top = sVar7;
  if ((s->dest).top < gSpriteClip.top) {
    (s->dest).top = gSpriteClip.top;
  }
  else if (gSpriteClip.bottom < (s->dest).top) {
    (s->dest).top = gSpriteClip.bottom;
  }
  if ((s->dest).bottom < gSpriteClip.top) {
    (s->dest).bottom = gSpriteClip.top;
  }
  else if (gSpriteClip.bottom < (s->dest).bottom) {
    (s->dest).bottom = gSpriteClip.bottom;
  }
  if ((s->dest).left < gSpriteClip.left) {
    (s->dest).left = gSpriteClip.left;
  }
  else if (gSpriteClip.right < (s->dest).left) {
    (s->dest).left = gSpriteClip.right;
  }
  if ((s->dest).right < gSpriteClip.left) {
    (s->dest).right = gSpriteClip.left;
  }
  else if (gSpriteClip.right < (s->dest).right) {
    (s->dest).right = gSpriteClip.right;
  }
  if (gSpriteClip.bottom < (s->dirty).bottom) {
    (s->dirty).bottom = gSpriteClip.bottom;
  }
  if ((s->dirty).left < gSpriteClip.left) {
    (s->dirty).left = gSpriteClip.left;
  }
  UnionRect(&s->dest,&s->dirty,&s->dirty);
  return;
}


// ===== DrawSprites @ 000204bc

/* Saves the backgrounds, draws the visible sprites (tint, frame) into the
   offscreen bitmap and copies the changed rectangles (or with
   gSpriteFullCopy the whole clip area) to the screen.
   [source: sprite.c]
   ---- analysis note:
   Named: saves backgrounds, draws all visible sprites (tint, frame) into the offscreen bitmap and
   copies dirty rects to the screen */

void DrawSprites(void)

{
  BitMap *pBVar1;
  short *psVar2;
  short sVar3;
  int i;
  Sprite *spr;
  GrafPort port;
  short savedRight;
  GrafPort *savedPort;
  
  if (gSpriteOffscreen != (BitMap **)0x0) {
    spr = gSprites;
    for (i = 0; savedPort = gThePort, i < 0x10; i = i + 1) {
      if ((((spr->flags & SPR_LOADED) != 0) && ((spr->flags & SPR_DRAWN) == 0)) &&
         ((spr->flags & SPR_VISIBLE) != 0)) {
        CopyBitsClipped(*gSpriteOffscreen,&spr->save,&spr->dest,&(spr->save).bounds,1,0);
      }
      spr = spr + 1;
    }
    OpenPort(&port);
    SetPortBits(*gSpriteOffscreen);
    pBVar1 = *gSpriteOffscreen;
    port.portRect.right = (pBVar1->bounds).right;
    port.portRect.bottom = (pBVar1->bounds).bottom;
    port.portRect.left = (pBVar1->bounds).left;
    port.portRect.top = (pBVar1->bounds).top;
    spr = gSprites + 0xf;
    for (i = 0xf; -1 < i; i = i + -1) {
      if ((((spr->flags & SPR_LOADED) != 0) && ((spr->flags & SPR_DRAWN) == 0)) &&
         ((spr->flags & SPR_VISIBLE) != 0)) {
        DrawSpriteMasked(&spr->image,&spr->mask,*gSpriteOffscreen,(Point *)&spr->drawRect,
                         spr->flags >> 4 & 1);
        if (spr->tint != '\0') {
          RecolorRect(&spr->dest,spr->tint + -1,(int)spr->tintTo);
        }
        if ((spr->flags & SPR_FRAME) != 0) {
          savedRight = (spr->dest).right;
          (spr->dest).right = (spr->drawRect).left + 23;
          if (0x13f < (spr->dest).right) {
            (spr->dest).right = 319;
          }
          psVar2 = &(spr->dest).bottom;
          *psVar2 = *psVar2 + -1;
          gThePort->fgColor = COLOR_WHITE;
          FrameRect(&spr->dest);
          gThePort->fgColor = COLOR_BLACK;
          (spr->dest).right = savedRight;
          psVar2 = &(spr->dest).bottom;
          *psVar2 = *psVar2 + 1;
        }
        spr->flags = spr->flags & ~SPR_DIRTY;
        spr->flags = spr->flags | SPR_DIRTY;
        spr->flags = spr->flags & ~SPR_DRAWN;
        spr->flags = spr->flags | SPR_DRAWN;
      }
      spr = spr + -1;
    }
    gThePort = savedPort;
    ClosePort();
    if (gSpriteFullCopy != 0) {
      CopyBitsClipped(*gSpriteOffscreen,&gThePort->portBits,&gSpriteClip,&gSpriteClip,1,0);
    }
    spr = gSprites + 0xf;
    for (i = 0xf; -1 < i; i = i + -1) {
      if (((spr->flags & SPR_LOADED) != 0) &&
         (((spr->flags & SPR_VISIBLE) != 0 || ((spr->flags & SPR_DIRTY) != 0)))) {
        if (gSpriteFullCopy == 0) {
          CopyBitsClipped(*gSpriteOffscreen,&gThePort->portBits,&spr->dirty,&spr->dirty,1,0);
        }
        sVar3 = (spr->dest).bottom;
        (spr->dirty).right = (spr->dest).right;
        (spr->dirty).bottom = sVar3;
        sVar3 = (spr->dest).top;
        (spr->dirty).left = (spr->dest).left;
        (spr->dirty).top = sVar3;
        spr->flags = spr->flags & ~SPR_DIRTY;
      }
      spr = spr + -1;
    }
  }
  return;
}


// ===== SetSceneMode @ 00020710

/* Sets the scene mode (see SceneMode in pirates.h).
   [source: sprite.c]
   ---- analysis note:
   Named: sets the scene/sprite mode 0x37614 */

void SetSceneMode(SceneMode mode)

{
  gSceneMode = mode;
  return;
}


// ===== GetSceneMode @ 00020720

/* Named: returns the scene/sprite mode 0x37614 */

SceneMode GetSceneMode(void)

{
  return gSceneMode;
}


// ===== AnimateSprites @ 0002072e

/* One frame of the engine-driven sprites 8-15: loads the frames the
   engines picked, sets xor / frame / tint from gSpriteAttr, positions them
   and their attachments, then draws the sparkles and all sprites.
   [source: sprite.c]
   ---- analysis note:
   Named: per frame: updates the 8 actor slots from ids 0x3e48e / positions 0x3d776, 0x3d786 / flags
   0x3a48e, sparkles, DrawSprites */

void AnimateSprites(void)

{
  SpriteAttr8 SVar1;
  MSprId id;
  char cVar2;
  long i;
  Sprite *s;
  
  EraseSprites();
  i = 0;
  s = gSprites + 8;
  do {
    if (7 < i) {
      DrawSeaSparkles();
      DrawSprites();
      return;
    }
    id = (MSprId)gSpriteFrame[i];
    if (gSpriteLoadedFrame[i] != id) {
      SpriteRelease(s);
      SpriteSetImage(s,id);
      gSpriteLoadedFrame[i] = id;
    }
    if ((s->flags & SPR_LOADED) != 0) {
      SVar1 = gSpriteAttr[i];
      if ((SVar1 & ATTR_XOR) == 0) {
        s->flags = s->flags & ~SPR_XOR;
      }
      else {
        s->flags = s->flags & ~SPR_XOR;
        s->flags = s->flags | SPR_XOR;
      }
      if ((SVar1 & ATTR_FRAME) == 0) {
        s->flags = s->flags & ~SPR_FRAME;
      }
      else {
        s->flags = s->flags & ~SPR_FRAME;
        s->flags = s->flags | SPR_FRAME;
      }
      if (gSceneMode == SCENE_SEA_BATTLE) {
        if ((SVar1 & ATTR_TINT1) == 0) {
          if ((SVar1 & ATTR_TINT2) == 0) goto LAB_00020836;
          s->tint = '\x01';
          cVar2 = '\r';
          goto LAB_00020832;
        }
LAB_000207f2:
        s->tint = '\x04';
        s->tintTo = '\0';
      }
      else if (gSceneMode == SCENE_MELEE) {
        if ((SVar1 & ATTR_TINT1) == 0) {
          if ((SVar1 & ATTR_TINT2) == 0) goto LAB_000207fe;
          cVar2 = '\v';
        }
        else {
          cVar2 = '\a';
        }
        s->tint = cVar2;
        cVar2 = '\x04';
LAB_00020832:
        s->tintTo = cVar2;
      }
      else {
        if ((SVar1 & ATTR_TINT1) != 0) goto LAB_000207f2;
LAB_000207fe:
        s->tint = '\0';
      }
LAB_00020836:
      if ((gSpriteX[i] == 0) || (gSpriteY[i] == 0)) {
        s->flags = s->flags & ~SPR_VISIBLE;
      }
      else {
        s->flags = s->flags & ~SPR_VISIBLE;
        s->flags = s->flags | SPR_VISIBLE;
        SpriteSetPosition(s,gSpriteX[i] + -24,gSpriteY[i] + -50);
      }
      if ((gSceneMode != SCENE_SEA_BATTLE) || (i == 1)) {
        SpriteUpdateAttachment(s,gSpriteAttr[i] & ATTACH_FLAG);
      }
      gSpriteAttr[i] = 0;
    }
    i = i + 1;
    s = s + 1;
  } while( true );
}


// ===== ResetSprites @ 000208e4

/* Empties the engine sprite tables.
   [source: sprite.c]
   ---- analysis note:
   Named: InitSprites and clears the 8 actor slots */

void ResetSprites(void)

{
  int i;
  
  InitSprites();
  for (i = 0; i < 8; i = i + 1) {
    gSpriteAttr[i] = 0;
    gSpriteY[i] = 0;
    gSpriteX[i] = 0;
    gSpriteLoadedFrame[i] = MSPR_NONE;
    gSpriteFrame[i] = MSPR_NONE;
  }
  return;
}


// ===== ShutdownSprites @ 0002094c

/* Restores the backgrounds and frees all slots.
   [source: sprite.c]
   ---- analysis note:
   Named: erases and releases all sprite slots */

void ShutdownSprites(void)

{
  long i;
  Sprite *s;
  
  EraseSprites();
  s = gSprites;
  for (i = 0; i < 0x10; i = i + 1) {
    SpriteRelease(s);
    s = s + 1;
  }
  SpriteShutdownNop();
  return;
}


// ===== SetSpriteClipRect @ 0002098a

/* Named: sets the sprite clip rect 0x3760a */

void SetSpriteClipRect(short left,short top,short right,short bottom)

{
  gSpriteClip.left = left;
  gSpriteClip.top = top;
  gSpriteClip.right = right;
  gSpriteClip.bottom = bottom;
  return;
}


// ===== SpriteUpdateAttachment @ 000209b2

/* Places the attachment of spr (the sprite 8 slots before it): a wake or
   splash steered by gSteerDir, or the flag at the mast for the heading.
   [source: sprite.c]
   ---- analysis note:
   Shows the attachment of actor sprite owner in the slot 8 below it (owner - 8): kind 0x10 MSpr
   0x100 + gSteerDir, 0x20 MSpr 0x200 + gSteerDir, 0x30 MSpr 0x100 at gAttachOffsets[gMouseHeading /
   16]; 0 (or no direction) hides it.
   Named: positions the attached sprite (flag/smoke/weapon, MSpr 0x100+dir) next to its owner by
   direction 0x3d5b0 */

void SpriteUpdateAttachment(Sprite *owner,AttachKind kind)

{
  Sprite *s;
  uint uVar1;
  int xorFlag;
  uint v;
  uint h;
  MSprId image;
  uint baseV;
  
  s = owner + -8;
  if ((kind == 0) || ((gSteerDir == 0 && (kind != ATTACH_FLAG)))) {
    s->flags = s->flags & ~SPR_VISIBLE;
    return;
  }
  if (kind == ATTACH_SPLASH) {
    image = gSteerDir + MSPR_BIG_WAKE;
  }
  else if (kind == ATTACH_WAKE) {
    image = gSteerDir + MSPR_COMPASS;
  }
  else {
    image = MSPR_COMPASS;
  }
  SpriteRelease(s);
  SpriteSetImage(s,image);
  h = ((owner->dest).left + (((*owner->res)->header).bounds.right >> 1)) -
      (((*owner[-8].res)->header).bounds.right >> 1);
  baseV = ((owner->dest).top + (((*owner->res)->header).bounds.bottom >> 1)) -
          (((*owner[-8].res)->header).bounds.bottom >> 1);
  if (kind == ATTACH_WAKE) {
    if ((gSteerDir & STEER_LEFT) != 0) {
      h = h - 16;
    }
    if ((gSteerDir & STEER_RIGHT) != 0) {
      h = h + 16;
    }
    v = baseV;
    if ((gSteerDir & STEER_UP) != 0) {
      v = baseV - 16;
    }
  }
  else {
    if (kind != ATTACH_SPLASH) {
      h = gAttachOffsets[(int)(uint)(gMouseHeading >> 4)].h + h & 0xfffe;
      v = gAttachOffsets[(int)(uint)(gMouseHeading >> 4)].v + baseV | 1;
      goto LAB_00020b26;
    }
    v = baseV + 20;
    uVar1 = h - 6;
    if ((gSteerDir & STEER_LEFT) != 0) {
      uVar1 = h - 0x1a;
    }
    h = uVar1;
    if ((gSteerDir & STEER_RIGHT) != 0) {
      h = h + 26;
    }
    if ((gSteerDir & STEER_UP) != 0) {
      v = baseV - 24;
    }
  }
  if ((gSteerDir & STEER_DOWN) != 0) {
    v = v + 16;
  }
LAB_00020b26:
  s->flags = s->flags & ~SPR_VISIBLE;
  s->flags = s->flags | SPR_VISIBLE;
  if (((kind == ATTACH_SPLASH) && ((gSteerDir & STEER_LEFT) != 0)) && (gFirePressed != false)) {
    xorFlag = 1;
  }
  else {
    xorFlag = 0;
  }
  s->flags = s->flags & ~SPR_XOR;
  s->flags = xorFlag << 4 | s->flags;
  SpriteSetPosition(s,h,v);
  return;
}


// ===== DrawWindIndicator @ 00020b70

/* The wind arrow (sprite WIND_SPRITE) at the position for direction dir.
   [source: sprite.c]
   ---- analysis note:
   Named: shows MSpr 0x44c in sprite 0x3e1d0 at the wind direction position (table 0x37656) */

void DrawWindIndicator(short dir)

{
  EraseSprites();
  SpriteRelease(gSprites + 7);
  SpriteSetImage(gSprites + 7,MSPR_WIND);
  SpriteSetPosition(gSprites + 7,gWindIndicatorPos[dir].h,gWindIndicatorPos[dir].v);
  gSprites[7].flags = gSprites[7].flags & ~SPR_VISIBLE | SPR_VISIBLE;
  DrawSprites();
  return;
}


// ===== FixupMSprBaseAddr @ 00020bd2

/* Points a bitmap handle's baseAddr at the pixels after its header.
   [source: sprite.c]
   ---- analysis note:
   Points the MSpr header bitmap at its pixel data: (*h)->header.baseAddr = (*h)->pixels.
   Needed after every (re)load because the handle's block can move. */

void FixupMSprBaseAddr(MSprResource **h)

{
  ((*h)->header).baseAddr = (Ptr)(*h)->pixels;
  return;
}


// ===== NewBitmap @ 00020bee

/* A width x height 4-plane bitmap in a new handle.
   [source: sprite.c]
   ---- analysis note:
   Allocates a bitmap handle: a 14-byte BitMap header (baseAddr = data + 14, rowBytes = ((width +
   15) & ~15) / 2, bounds 0,0,width,height) followed by the 4-plane pixels. Returns NULL if
   NewHandle fails.
   Named: allocates a handle with a 14-byte bitmap header + w x h 4-plane image */

BitMap ** NewBitmap(short width,short height)

{
  BitMap *pBVar1;
  int iVar2;
  BitMap **ppBVar3;
  
  iVar2 = (int)(width + 0xfU & 0xfff0) >> 1;
  ppBVar3 = (BitMap **)NewHandle((long)(height * iVar2) + 0xe);
  if (ppBVar3 != (BitMap **)0x0) {
    pBVar1 = *ppBVar3;
    pBVar1->rowBytes = iVar2;
    (pBVar1->bounds).left = 0;
    (pBVar1->bounds).top = 0;
    (pBVar1->bounds).bottom = height;
    (pBVar1->bounds).right = width;
    pBVar1->baseAddr = (Ptr)(pBVar1 + 1);
  }
  return ppBVar3;
}


// ===== DisposeBitmap @ 00020c72

/* Named: DisposeHandle of a bitmap */

void DisposeBitmap(BitMap **h)

{
  DisposeHandle((Handle)h);
  return;
}


// ===== InitSeaSparkles @ 00020c86

/* Starts the glitter for a map view of the given number of tile rows: 12
   sparkles on the full view, else 6, each at a random phase.
   [source: sparkle.c]
   ---- analysis note:
   Named: starts the water glitter effect (6 or 12 sparkles) */

void InitSeaSparkles(short rows)

{
  ulong uVar1;
  int i;
  Sparkle *sp;
  
  gSparklesOn = '\x01';
  gSparkleRows = rows;
  if (rows == 0x18) {
    gSparkleCount = 0xc;
  }
  else {
    gSparkleCount = 6;
  }
  sp = gSparkles;
  for (i = 0; i < gSparkleCount; i = i + 1) {
    PlaceSparkle(sp);
    if (sp->phase != PHASE_PLACE) {
      uVar1 = XbiosRandom();
      sp->phase = (SparklePhase)((uVar1 & 0xffff) % 0x14);
    }
    sp = sp + 1;
  }
  return;
}


// ===== StopSeaSparkles @ 00020cf8

/* Turns the glitter off.
   [source: sparkle.c]
   ---- analysis note:
   Named: turns the glitter effect off */

void StopSeaSparkles(void)

{
  gSparklesOn = '\0';
  return;
}


// ===== PlaceSparkle @ 00020d06

/* Puts a sparkle on a random tile of the view; if that is not open sea it
   stays unplaced (phase 20) and tries again next time.
   [source: sparkle.c]
   ---- analysis note:
   Named: random sea tile position for one sparkle */

void PlaceSparkle(Sparkle *sp)

{
  int iVar1;
  int iVar2;
  ulong uVar3;
  
  uVar3 = XbiosRandom();
  iVar1 = (int)((uVar3 & 0xffff) % 0x23) + 2;
  uVar3 = XbiosRandom();
  iVar2 = (int)((uVar3 & 0xffff) % 0x17) + 1;
  if (((iVar2 < gSparkleRows) && ('W' < (char)gScreenTiles[iVar2][iVar1])) &&
     ((char)gScreenTiles[iVar2][iVar1] < '^')) {
    sp->phase = PHASE_START;
    sp->h = iVar1 * 8 + 1;
    sp->v = iVar2 * 8 + 5;
  }
  else {
    sp->phase = PHASE_PLACE;
  }
  return;
}


// ===== DrawSeaSparkles @ 00020d98

/* One step of the glitter: every sparkle counts its phase down and draws its
   star of the moment, on the screen and in the sprite offscreen bitmap.
   [source: sparkle.c]
   ---- analysis note:
   Named: draws/animates the sparkle pixels */

void DrawSeaSparkles(void)

{
  short *psVar1;
  GrafPort *pGVar2;
  int i;
  Sparkle *sp;
  short sVar3;
  BitMap *offscreen;
  Ptr savedBaseAddr;
  short savedBottom;
  ColorIndex savedFgColor;
  undefined2 savedLeft;
  undefined2 savedRight;
  undefined2 savedRowBytes;
  undefined2 savedTop;
  undefined2 sparkleH;
  undefined2 sparkleH2;
  undefined2 sparkleV;
  undefined2 sparkleV2;
  
  offscreen = *gSpriteOffscreen;
  if (gSparklesOn != '\0') {
    if (gSparkleRows == 0x18) {
      CycleWaterColors();
    }
    savedBottom = (gThePort->portBits).bounds.bottom;
    savedTop = (gThePort->portBits).bounds.top;
    savedRight = (gThePort->portBits).bounds.right;
    savedRowBytes = (gThePort->portBits).rowBytes;
    savedLeft = (gThePort->portBits).bounds.left;
    savedBaseAddr = (gThePort->portBits).baseAddr;
    savedFgColor = gThePort->fgColor;
    sp = gSparkles;
    for (i = 0; i < gSparkleCount; i = i + 1) {
      switch(sp->phase) {
      case 0:
        gThePort->fgColor = COLOR_BLUE;
        MoveTo(sp->h + 2,sp->v);
        Line(0,0);
        pGVar2 = gThePort;
        (gThePort->portBits).bounds.bottom = (offscreen->bounds).bottom;
        sVar3 = (offscreen->bounds).right;
        (pGVar2->portBits).bounds.top = (offscreen->bounds).top;
        (pGVar2->portBits).bounds.right = sVar3;
        sVar3 = (offscreen->bounds).left;
        (pGVar2->portBits).rowBytes = offscreen->rowBytes;
        (pGVar2->portBits).bounds.left = sVar3;
        (pGVar2->portBits).baseAddr = offscreen->baseAddr;
        Line(0,0);
        pGVar2 = gThePort;
        (gThePort->portBits).bounds.bottom = savedBottom;
        (pGVar2->portBits).bounds.top = savedTop;
        (pGVar2->portBits).bounds.right = savedRight;
        (pGVar2->portBits).rowBytes = savedRowBytes;
        (pGVar2->portBits).bounds.left = savedLeft;
        (pGVar2->portBits).baseAddr = savedBaseAddr;
        sp->phase = PHASE_PLACE;
        goto LAB_000211ac;
      case 1:
        MoveTo(sp->h + 1,sp->v);
        gThePort->fgColor = COLOR_BLUE;
        Line(0,0);
        (gThePort->pnLoc).h = (gThePort->pnLoc).h + 2;
        Line(0,0);
        pGVar2 = gThePort;
        (gThePort->portBits).bounds.bottom = (offscreen->bounds).bottom;
        sVar3 = (offscreen->bounds).right;
        (pGVar2->portBits).bounds.top = (offscreen->bounds).top;
        (pGVar2->portBits).bounds.right = sVar3;
        sVar3 = (offscreen->bounds).left;
        (pGVar2->portBits).rowBytes = offscreen->rowBytes;
        (pGVar2->portBits).bounds.left = sVar3;
        (pGVar2->portBits).baseAddr = offscreen->baseAddr;
        Line(0,0);
        (gThePort->pnLoc).h = (gThePort->pnLoc).h + -2;
        break;
      default:
        goto switchD_00020e0c_caseD_2;
      case 3:
        gThePort->fgColor = COLOR_BLUE;
        MoveTo(sp->h + 2,sp->v + -1);
        Line(0,0);
        psVar1 = &(gThePort->pnLoc).v;
        *psVar1 = *psVar1 + 1;
        gThePort->fgColor = COLOR_TEXT;
        Line(0,0);
        gThePort->fgColor = COLOR_BLUE;
        (gThePort->pnLoc).h = (gThePort->pnLoc).h + -2;
        Line(0,0);
        (gThePort->pnLoc).h = (gThePort->pnLoc).h + 4;
        Line(0,0);
        pGVar2 = gThePort;
        (gThePort->portBits).bounds.bottom = (offscreen->bounds).bottom;
        sVar3 = (offscreen->bounds).right;
        (pGVar2->portBits).bounds.top = (offscreen->bounds).top;
        (pGVar2->portBits).bounds.right = sVar3;
        sVar3 = (offscreen->bounds).left;
        (pGVar2->portBits).rowBytes = offscreen->rowBytes;
        (pGVar2->portBits).bounds.left = sVar3;
        (pGVar2->portBits).baseAddr = offscreen->baseAddr;
        gThePort->fgColor = COLOR_BLUE;
        MoveTo(sp->h + 2,sp->v + -1);
        Line(0,0);
        psVar1 = &(gThePort->pnLoc).v;
        *psVar1 = *psVar1 + 1;
        gThePort->fgColor = COLOR_TEXT;
        Line(0,0);
        gThePort->fgColor = COLOR_BLUE;
        (gThePort->pnLoc).h = (gThePort->pnLoc).h + -2;
        Line(0,0);
        (gThePort->pnLoc).h = (gThePort->pnLoc).h + 4;
        break;
      case 6:
        gThePort->fgColor = COLOR_TEXT;
        sparkleH = sp->h;
        sparkleV = sp->v;
        MoveTo(sparkleH,sparkleV);
        Line(4,0);
        (gThePort->pnLoc).h = (gThePort->pnLoc).h + -2;
        gThePort->fgColor = COLOR_BLUE;
        Line(0,0);
        psVar1 = &(gThePort->pnLoc).v;
        *psVar1 = *psVar1 + -1;
        gThePort->fgColor = COLOR_WHITE;
        Line(0,0);
        pGVar2 = gThePort;
        (gThePort->portBits).bounds.bottom = (offscreen->bounds).bottom;
        sVar3 = (offscreen->bounds).right;
        (pGVar2->portBits).bounds.top = (offscreen->bounds).top;
        (pGVar2->portBits).bounds.right = sVar3;
        sVar3 = (offscreen->bounds).left;
        (pGVar2->portBits).rowBytes = offscreen->rowBytes;
        (pGVar2->portBits).bounds.left = sVar3;
        (pGVar2->portBits).baseAddr = offscreen->baseAddr;
        gThePort->fgColor = COLOR_TEXT;
        sparkleH2 = sp->h;
        sparkleV2 = sp->v;
        MoveTo(sparkleH2,sparkleV2);
        Line(4,0);
        (gThePort->pnLoc).h = (gThePort->pnLoc).h + -2;
        gThePort->fgColor = COLOR_BLUE;
        Line(0,0);
        psVar1 = &(gThePort->pnLoc).v;
        *psVar1 = *psVar1 + -1;
        gThePort->fgColor = COLOR_WHITE;
        break;
      case 8:
        gThePort->fgColor = COLOR_TEXT;
        MoveTo(sp->h + 1,sp->v);
        Line(2,0);
        pGVar2 = gThePort;
        (gThePort->portBits).bounds.bottom = (offscreen->bounds).bottom;
        sVar3 = (offscreen->bounds).right;
        (pGVar2->portBits).bounds.top = (offscreen->bounds).top;
        (pGVar2->portBits).bounds.right = sVar3;
        sVar3 = (offscreen->bounds).left;
        (pGVar2->portBits).rowBytes = offscreen->rowBytes;
        (pGVar2->portBits).bounds.left = sVar3;
        (pGVar2->portBits).baseAddr = offscreen->baseAddr;
        sVar3 = -2;
        goto LAB_00020e64;
      case 10:
        gThePort->fgColor = COLOR_TEXT;
        MoveTo(sp->h + 2,sp->v);
        Line(0,0);
        pGVar2 = gThePort;
        (gThePort->portBits).bounds.bottom = (offscreen->bounds).bottom;
        sVar3 = (offscreen->bounds).right;
        (pGVar2->portBits).bounds.top = (offscreen->bounds).top;
        (pGVar2->portBits).bounds.right = sVar3;
        sVar3 = (offscreen->bounds).left;
        (pGVar2->portBits).rowBytes = offscreen->rowBytes;
        (pGVar2->portBits).bounds.left = sVar3;
        (pGVar2->portBits).baseAddr = offscreen->baseAddr;
        break;
      case PHASE_PLACE:
        PlaceSparkle(sp);
        goto LAB_000211ac;
      }
      sVar3 = 0;
LAB_00020e64:
      Line(sVar3,0);
      pGVar2 = gThePort;
      (gThePort->portBits).bounds.bottom = savedBottom;
      (pGVar2->portBits).bounds.top = savedTop;
      (pGVar2->portBits).bounds.right = savedRight;
      (pGVar2->portBits).rowBytes = savedRowBytes;
      (pGVar2->portBits).bounds.left = savedLeft;
      (pGVar2->portBits).baseAddr = savedBaseAddr;
switchD_00020e0c_caseD_2:
      sp->phase = sp->phase - 1;
LAB_000211ac:
      sp = sp + 1;
    }
    gThePort->fgColor = savedFgColor;
  }
  return;
}


// ===== CycleWaterColors @ 000211c8

/* Every other call: colour 5 steps through gWaterColorsA, colour 11 through
   gWaterColorsB.
   [source: sparkle.c] */

void CycleWaterColors(void)

{
  bool bVar1;
  long lVar2;
  
  bVar1 = 0 < gWaterFrame;
  gWaterFrame = gWaterFrame + 1;
  if (bVar1) {
    gWaterFrame = 0;
    if (5 < gWaterIndexA) {
      gWaterIndexA = 0;
    }
    lVar2 = (long)gWaterIndexA;
    gWaterIndexA = gWaterIndexA + 1;
    Setcolor(COLOR_WATER_A,gWaterColorsA[lVar2]);
    if (5 < gWaterIndexB) {
      gWaterIndexB = 0;
    }
    lVar2 = (long)gWaterIndexB;
    gWaterIndexB = gWaterIndexB + 1;
    Setcolor(COLOR_WATER_B,gWaterColorsB[lVar2]);
  }
  return;
}


// ===== Duel @ 00021254

/* One-to-one sword fight against opponent (a captain or a kind of opponent)
   of nation, with the given skill. Returns Melee(): FIGHT_WON, FIGHT_FLED or FIGHT_LOST.
   [source: melee.c]
   ---- analysis note:
   One-to-one sword fight: MeleeRecord {men 1/1, morale 9/9, opponent, nation, skill, MELEE_DUEL};
   returns Melee(anim, &rec): 1 won, 0 fled, -1 lost. Used for villains, rival suitors, a town
   challenge
   (ArriveAtTown) and mutiny leaders (AdvanceDays).
   Game rules, see analysis/game_rules.md */

FightResult Duel(AnimId anim,short opponent,NationW nation,short skill)

{
  FightResult FVar1;
  MeleeRecord rec;
  
  rec.menE = 1;
  rec.menP = 1;
  rec.moraleE = 9;
  rec.moraleP = 9;
  rec.opponent = (byte)opponent;
  rec.nation = (Nation8)nation;
  rec.skill = (byte)skill;
  rec.mode = MELEE_DUEL;
  FVar1 = Melee(anim,&rec);
  return FVar1;
}


// ===== Melee @ 0002129e

/* The fight scene: picture anim, title, weapon menu (not in the intro
   fight), panel, MeleeSetup(), then the outcome. Returns FIGHT_WON,
   FIGHT_FLED or FIGHT_LOST.
   [source: melee.c]
   ---- analysis note:
   Fight scene: shows picture anim and the title (nation adjective + opponent role, or the captain's
   name), offers the weapon menu (not in the intro fight), runs MeleeSetup(rec, weapon) and handles
   the outcome (crew battle lost -> CapturedByEnemy, crew losses subtracted; duel lost -> CStr 301).
   Returns 1 won, 0 fled, -1 lost.
   Game rules, see analysis/game_rules.md */

FightResult Melee(AnimId anim,MeleeRecord *rec)

{
  ushort crc;
  char *format;
  Handle h;
  int byteCount;
  short sVar2;
  char *pcVar1;
  undefined2 uVar3;
  undefined2 uVar4;
  char *pcVar5;
  short y;
  Weapon weapon_00;
  FightResult result;
  char nationText [32];
  char opponentName [32];
  char labelFmt [64];
  Rect panel;
  Weapon weapon;
  int menBefore;
  
  menBefore = rec->menP;
  PreloadResource(RT_CSTL,CSTL_MORALE);
                    /* Tamper check: CRC16(CRC16_Words 0x1f51a, 66 words, init 0x01D8, poly 0x07A9)
                       must be 0x3FB5, else Pterm(2). */
  crc = CRC16_Args((ushort *)CRC16_Words,crc_code_words,0x1d8,0x7a9);
  if (crc != 0x3fb5) {
                    /* WARNING: Subroutine does not return */
    Pterm(2);
  }
  SetSceneMode(SCENE_MELEE);
  InitCursor();
  if (rec->mode != MELEE_INTRO) {
    PreloadResource(RT_CSTL,CSTL_WEAPONS);
    weapon = ShowCStrMenu(96,144,CSTR_WHICH_WEAPON_WILL_USE);
  }
  HideCursor();
  ClearScreen();
  DrawPicture(11,24,anim);
  gAnimsRunning = false;
  SetSpriteClipRect(16,28,gSceneWidth * 2 + 16,gSceneHeight + 32);
  if (rec->mode != MELEE_INTRO) {
    panel.left = 24;
    panel.top = 148;
    panel.right = 296;
    panel.bottom = 196;
    FillRectColor(&panel,gThePort->bkColor);
    DrawWindowFrame(&panel,2);
  }
  nationText[0] = '\0';
  if (((rec->mode == MELEE_CREW) && (rec->nation != NATION_UNKNOWN)) && (rec->nation != NATION_NONE)
     ) {
    FormatIndString(nationText,CSTL_NATION_ADJ,(uint)rec->nation);
    strcat(nationText,sMeleeSpace);
  }
  if (rec->nation == NATION_NONE) {
    FormatCaptainName((uint)rec->opponent,opponentName);
  }
  else {
    FormatIndString(opponentName,CSTL_OPPONENT_KINDS,(uint)rec->opponent);
  }
  pcVar1 = opponentName;
  pcVar5 = nationText;
  uVar3 = 3;
  uVar4 = 0xe4fa;
  format = FormatIndString(labelFmt,CSTL_MELEE_LABELS,ML_TITLE);
  h = FormatCString(format,uVar3,uVar4,(int)((ulong)pcVar5 >> 0x10),(int)pcVar5,
                    (int)((ulong)pcVar1 >> 0x10),(int)pcVar1);
  uVar3 = (undefined2)((ulong)h >> 0x10);
  uVar4 = SUB42(h,0);
  HLock(h);
  y = 1;
  byteCount = strlen(*h);
  sVar2 = TextWidthNoCodes(*h,0,byteCount);
  ShowTextWindowHandle(160 - (sVar2 / 2 + 14),y,(Handle)CONCAT22(uVar3,uVar4));
  DisposeHandle(h);
  if (rec->mode != MELEE_INTRO) {
    gThePort->fgColor = COLOR_TEXT;
    MoveTo(96,164);
    if ((rec->nation == NATION_NONE) && ((rec->opponent & 0x80) == 0)) {
      pcVar1 = strchr(opponentName,0x20);
      pcVar1 = pcVar1 + 1;
    }
    else {
      pcVar1 = opponentName;
    }
    DrawCString(pcVar1);
    MoveTo(192,164);
    DrawCString(gPlayerName);
    MoveTo(36,172);
    FormatIndString(nationText,CSTL_MELEE_LABELS,ML_FORCE);
    DrawCString(nationText);
    MoveTo(36,180);
    FormatIndString(nationText,CSTL_MELEE_LABELS,ML_MORALE);
    DrawCString(nationText);
    MoveTo(36,188);
    FormatIndString(nationText,CSTL_MELEE_LABELS,ML_WEAPON);
    DrawCString(nationText);
  }
  gMouseKeysEnabled = 0;
  if (rec->mode == MELEE_INTRO) {
    weapon_00 = WEAPON_RAPIER;
  }
  else {
    weapon_00 = weapon;
  }
  result = MeleeSetup(rec,weapon_00);
  do {
    sVar2 = WaitMouseUp();
  } while (sVar2 != 0);
  ClearScreen();
  gMouseKeysEnabled = 1;
  if (rec->mode != MELEE_INTRO) {
    if ((result == FIGHT_WON) || (rec->mode == MELEE_CREW)) {
      if (result == FIGHT_LOST) {
        CapturedByEnemy();
        result = FIGHT_FLED;
      }
      else if (rec->mode == MELEE_CREW) {
        gParty.crew = gParty.crew - (menBefore - rec->menP);
      }
    }
    else {
      ShowCStrWindow(16,16,CSTR_DISGRACED_YOURSELF_PERSONAL_COMBAT);
      WaitClickToContinue(96,176);
      gFame = -1;
    }
  }
  SetSceneMode(SCENE_SAILING);
  return result;
}


// ===== CapturedByEnemy @ 000216e0

/* A lost crew battle: one more wound, the prison picture, and the way back
   (next to the town, if it was one of ours).
   [source: melee.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void CapturedByEnemy(void)

{
  short sVar2;
  char *pcVar1;
  char away;
  char buf [32];
  bool awayReg;
  
  if ((gCurrentCity->nation == gCityNation) && (gCurrentCityIndex <= gTownCount)) {
    awayReg = false;
  }
  else {
    awayReg = true;
  }
  SetSceneMode(SCENE_SAILING);
  gWounds = gWounds + 1;
  DrawPicture(16,64,ANIM_PRISON);
  strcpy(buf,gCurrentCity->name);
  if (awayReg) {
    FormatIndString(buf,CSTL_MELEE_LABELS,ML_THE_SHIP);
  }
  ShowCStrWindowFormatted(8,8,CSTR_MEN_FLEE_PANIC_TIDE,(int)((ulong)buf >> 0x10),(int)buf);
  WaitClickToContinue(96,176);
  if (!awayReg) {
    sVar2 = PlacePartyNextToTown(gCurrentCity);
    gVoyageResume = (VoyageResume8)sVar2;
  }
  Imprisoned();
  gWrapWidth = 192;
  pcVar1 = FormatIndString(buf,CSTL_DIFFICULTY_ARTICLE,(uint)gDifficulty);
  ShowCStrWindowFormatted
            (-1,80,CSTR_FORMER_COMRADES_TAKE_PITY,(int)((ulong)pcVar1 >> 0x10),(int)pcVar1);
  WaitClickToContinue(96,176);
  return;
}


// ===== MeleeSetup @ 00021802

/* Builds the engine block from rec (weapon 0 rapier, 1 longsword,
   2 cutlass) and runs MeleeStep until the fight ends. Writes the surviving
   men back. Returns FIGHT_WON, FIGHT_FLED or FIGHT_LOST.
   [source: melee.c]
   ---- analysis note:
   Builds the 0xA0-byte engine block from rec (see land_and_melee.md A.1) and runs MeleeStep until
   the fight ends; weapon 0 Rapier, 1 Longsword, 2 Cutlass. Writes the surviving men back to
   rec->menP / menE. Returns 2 - event: 1 won, 0 fled, -1 lost.
   Game rules, see analysis/game_rules.md */

FightResult MeleeSetup(MeleeRecord *rec,Weapon weapon)

{
  long lVar1;
  long lVar2;
  int i;
  Rect moraleRect;
  char text [32];
  MeleeBlock block;
  
  InitBattleStruct((EngineBlock *)&block,SKILL_FENCING,(ulong)rec->skill);
  block.menP = rec->menP;
  block.menE = rec->menE;
  lVar1 = lrmul((long)rec->menE,(long)rec->moraleE);
  lVar2 = lrmul((long)rec->menP,(long)rec->moraleP);
  lVar1 = lVar1 + lVar2;
  lVar2 = lrmul((long)rec->moraleP,0x1f);
  lVar2 = lrmul((long)rec->menP,lVar2);
  lVar1 = lrdiv(lVar2,lVar1);
  block.playerPoints = (int)lVar1 + 8;
  block.enemyPoints = 0x2f - block.playerPoints;
  block.playerWeapon = weapon;
  block.mode = (short)(char)rec->mode;
  if (rec->mode == MELEE_CREW) {
    lVar1 = Random();
    block.enemyWeapon = ((uint)lVar1 & 1) + WEAPON_LONGSWORD;
    MoveTo(96,172);
    FormatIndString(text,CSTL_MELEE_LABELS,ML_MEN);
    DrawCString(text);
    MoveTo(192,172);
    DrawCString(text);
  }
  else {
    block.enemyWeapon = WEAPON_RAPIER;
  }
  Setcolor(COLOR_WEAPON,gMeleeWeaponColors[(int)block.enemyWeapon]);
  if (rec->mode != MELEE_INTRO) {
    MoveTo(96,188);
    FormatIndString(text,CSTL_WEAPONS,block.enemyWeapon);
    DrawCString(text);
    MoveTo(192,188);
    FormatIndString(text,CSTL_WEAPONS,weapon);
    DrawCString(text);
  }
  block.moveTableOfs = 0x235c;
  block.textXEnemy = 96;
  block.textXPlayer = 192;
  block.textY = 172;
  for (i = 0; i < 0x10; i = i + 1) {
    *(undefined1 *)((long)&gMoveHistory_gLandUnits[0].x + (long)i) = 5;
  }
  ResetSprites();
  moraleRect.left = 96;
  moraleRect.right = 256;
  moraleRect.top = 174;
  moraleRect.bottom = 181;
  gThePort->mode = MODE_OPAQUE;
  do {
    MeleeStep(&block);
    if ((gEngineResult.code == 4) && (rec->mode != MELEE_INTRO)) {
      FillRectColor(&moraleRect,gThePort->bkColor);
      MoveTo(96,180);
      FormatIndString(text,CSTL_MORALE,block.enemyPoints / 8);
      DrawCString(text);
      MoveTo(192,180);
      FormatIndString(text,CSTL_MORALE,block.playerPoints / 8);
      DrawCString(text);
    }
  } while (gEngineResult.code == 4);
  gThePort->mode = MODE_NORMAL;
  ShutdownSprites();
  ClearScreen();
  InitCursor();
  rec->menP = block.menP;
  rec->menE = block.menE;
  return 2 - gEngineResult.code;
}


// ===== TavernTellExploits @ 00021b40

/* The tavernkeeper listens to the story of your last notable deed
   (from the ship's log).
   [source: tavern.c]
   ---- analysis note:
   Named: tavern portrait (Anim 0x32) and CStr 0xa2 "The tavernkeeper listens ... as you describe
   %s" with the last notable log event (CSt# 0x8e) */

void TavernTellExploits(void)

{
  long lVar1;
  char *pcVar2;
  Handle formatReg;
  char *pcVar3;
  LogEntry *entryReg;
  LogEntry *entry;
  LogType exploit;
  Handle format;
  Handle text;
  char buf [32];
  char word [32];
  byte nation;
  
  lVar1 = (long)(int)gCurrentCityIndex;
  DrawPictureEx(8,88,ANIM_TAV,(uint)gTavernPictureVariants[lVar1][0],
                (uint)gTavernPictureVariants[lVar1][1]);
  GetLastPictureVariants(gTavernPictureVariants[lVar1],gTavernPictureVariants[lVar1] + 1);
  entryReg = gLog + (gLogCount + -1);
  if (gLog[gLogCount + -1].type != LOG_VISIT) goto LAB_00021bb8;
  do {
    entryReg = entryReg + -1;
LAB_00021bb8:
  } while ((((LOG_BURIED_TREASURE < entryReg->type) && (entryReg->type < LOG_TOWN_CAPTURED)) ||
           (LOG_RELATIVE_FOUND < entryReg->type)) && ((LogEntry *)((long)&gLogCount + 1) < entryReg)
          );
  if ((entryReg < gLog) || ((entryReg->type == LOG_VISIT && (entryReg->param == gCurrentCityIndex)))
     ) {
    exploit = 0;
  }
  else {
    exploit = entryReg->type & (LOG_DELIVER_LETTER|LOG_ACCEPT_RESCUE);
  }
  pcVar2 = FormatIndString(buf,CSTL_TAVERN_EXPLOITS,exploit);
  formatReg = GetCStr(CSTR_TAVERNKEEPER_LISTENS_INTEREST_DESCRIBE);
  formatReg = FormatHandle(formatReg,pcVar2);
  switch(exploit) {
  case LOG_VISIT:
  case LOG_PLUNDERED:
  case LOG_ATTACK_REPULSED:
    pcVar2 = gCityData.cities[(int)(uint)entryReg->param].name;
    break;
  case LOG_PROMOTED:
    pcVar2 = FormatIndString(word,CSTL_RANK_TITLES,entryReg->param & 0x3f);
    nation = entryReg->param >> 6;
    goto LAB_00021ca2;
  case LOG_SHIP_CAPTURED:
  case LOG_SHIP_SUNK:
  case LOG_SHIP_ENGAGED:
    FormatIndString(word,CSTL_SHIP_TYPES,entryReg->param & 0xf);
    if (('@' < word[0]) && (word[0] < '[')) {
      word[0] = word[0] + ' ';
    }
    pcVar2 = word;
    nation = entryReg->param >> 4;
LAB_00021ca2:
    pcVar3 = FormatIndString(buf,CSTL_NATION_ADJ_ARTICLE,(uint)nation);
LAB_00021d4c:
    text = FormatHandle(formatReg,(int)((ulong)pcVar3 >> 0x10),(int)pcVar3,pcVar2);
    goto LAB_00021d60;
  default:
    text = formatReg;
    goto LAB_00021d60;
  case LOG_TOWN_CAPTURED:
    pcVar2 = FormatIndString(buf,CSTL_NATION_ADJ,entryReg->param & 3);
    pcVar3 = gCityData.cities[entryReg->param >> 2].name;
    goto LAB_00021d4c;
  case LOG_RELATIVE_FOUND:
    pcVar2 = FormatIndString(buf,CSTL_RELATIVES,(uint)entryReg->param);
  }
  text = FormatHandle(formatReg,pcVar2);
LAB_00021d60:
  if (formatReg != text) {
    DisposeHandle(formatReg);
  }
  ShowTextWindowHandle(16,16,text);
  DisposeHandle(text);
  WaitClickToContinue(96,176);
  return;
}


// ===== TavernRecruit @ 00021dac

/* Men willing to sign on: more in big towns and for a famous captain,
   at least a minimum on a small crew, at most what the fleet can carry.
   Returns 1 if the offer was made.
   [source: tavern.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short TavernRecruit(void)

{
  ulong uVar1;
  int men;
  int iVar3;
  uint uVar4;
  char *pcVar2;
  short sVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  char fame [16];
  char rankTitle [16];
  
  uVar4 = (uint)gCurrentCity->citizens100;
  if (uVar4 == 0) {
    men = 0;
  }
  else {
    uVar1 = XbiosRandom();
    men = (int)((uVar1 & 0xffff) % (ulong)uVar4);
  }
  uVar6 = 0;
  uVar7 = 9;
  uVar1 = vrmul((long)(int)(men + uVar4),(ulong)((gFame + 7) - (uint)gDifficulty));
  uVar1 = vrdiv(uVar1,CONCAT22(uVar6,uVar7));
  men = (int)uVar1;
  iVar3 = (4 - (uint)gDifficulty) * 6;
  if ((gParty.crew < (4 - (uint)gDifficulty) * 0x18) && (men < iVar3)) {
    men = iVar3;
  }
  uVar4 = ((uint)gParty.fleetPoints + (uint)gParty.shipCount * 2) * 0x10;
  if (uVar4 < gParty.crew + men) {
    men = uVar4 - gParty.crew;
  }
  if ((men < 3) || ((gVisitFlags & VF_TAVERN_DONE) != VF_NONE)) {
    sVar5 = 0;
  }
  else {
    ClearScreen();
    DrawPicture(8,88,ANIM_CREW);
    uVar8 = 3;
    uVar9 = 0xe4fa;
    iVar3 = men;
    pcVar2 = FormatIndString(rankTitle,CSTL_RANK_TITLES,(uint)gRank[(int)gCityNation]);
    uVar6 = (undefined2)((ulong)pcVar2 >> 0x10);
    uVar7 = SUB42(pcVar2,0);
    pcVar2 = FameWord(fame);
    sVar5 = ShowCStrMenuFormatted
                      (48,2,CSTR_LOOK_ITS_SEA_DOG,(int)((ulong)pcVar2 >> 0x10),(int)pcVar2,uVar6,
                       uVar7,uVar8,uVar9,iVar3);
    if (sVar5 == CHOICE_SIGN_UP) {
      gParty.crew = men + gParty.crew;
    }
    sVar5 = 1;
  }
  return sVar5;
}


// ===== TavernInfoSeller @ 00021efe

/* A traveller offers news of town for price gold (NO_OFFER means no
   offer). Returns 1 if the offer was made.
   [source: tavern.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

short TavernInfoSeller(short town,ushort price)

{
  long lVar1;
  City *city;
  YesNo choice;
  short sVar2;
  
  city = gCityData.cities + town;
  if (price == 5) {
    sVar2 = 0;
  }
  else {
    ClearScreen();
    DrawPicture(8,8,ANIM_INFORMAN);
    lVar1 = (long)town * 0x1c + 0x39be0;
    choice = ShowCStrMenuFormatted
                       (176,112,CSTR_TRAVELLER_FROM_OFFERS_SELL,(int)((ulong)lVar1 >> 0x10),
                        (int)lVar1,price);
    if (choice == MENU_YES) {
      sVar2 = PayGold(price);
      if (sVar2 != 0) {
        city->flags = city->flags | CITY_KNOWN;
        ShowCityInfo(city,176,2);
        WaitClickToContinue(96,176);
        InquireAboutVillains(INFORMANT_TRAVELLERS,town);
      }
    }
    sVar2 = 1;
  }
  return sVar2;
}


// ===== TavernMapSeller @ 00021fb2

/* One time in five a scruffy pirate sells a piece of a treasure map for
   500 gold. Returns 1 if the offer was made.
   [source: tavern.c]
   ---- analysis note:
   Named: 1 in 5: CStr 0x116 scruffy pirate sells part of a treasure map for 500 gold (PayGold 50,
   AddTreasureMapPiece 0) */

short TavernMapSeller(void)

{
  ulong uVar1;
  short sVar2;
  
  if ((gHiddenSites[0].pieces == 0x1f) || (uVar1 = XbiosRandom(), (int)((uVar1 & 0xffff) % 5) != 0))
  {
    return 0;
  }
  ClearScreen();
  DrawPicture(152,88,ANIM_MAP);
  sVar2 = ShowCStrMenu(8,16,CSTR_DARK_CORNER_TAVERN_SCRUFFY);
  if ((sVar2 == CHOICE_BUY_MAP) && (sVar2 = PayGold(0x32), sVar2 != 0)) {
    AddTreasureMapPiece(SITE_TREASURE);
  }
  return 1;
}


// ===== VisitTavern @ 00022030

/* A visit to the tavern.
   [source: tavern.c]
   ---- analysis note:
   Game rules, see analysis/game_rules.md */

void VisitTavern(void)

{
  ushort price;
  uint uVar1;
  ulong uVar2;
  int iVar3;
  
  ClearScreen();
  TavernTellExploits();
  VerifyLoaderVectors_B();
  TavernRecruit();
  do {
    gVisitFlags = gVisitFlags | VF_TAVERN_DONE;
    CheckEvilSpaniardInTown();
    uVar2 = XbiosRandom();
    price = (int)((uVar2 & 0xffff) % 10) + 5;
    if (gTownCount == 0) {
      iVar3 = 0;
    }
    else {
      uVar2 = XbiosRandom();
      iVar3 = (int)((uVar2 & 0xffff) % (ulong)gTownCount);
    }
  } while (((gCityData.cities[iVar3].flags & CITY_KNOWN) != CITY_NONE) && (price != 5));
  TavernInfoSeller(iVar3,price);
  if (((gMission.type == MISSION_LETTER) || (gMission.type == MISSION_DOCUMENTS)) &&
     ((char)gMission.targetTown == gCurrentCityIndex)) {
    MissionReached();
  }
  TavernMapSeller();
  iVar3 = gDay + gYearsInEra * 0x168;
  uVar1 = iVar3 - gLastEncounterDay;
  gLastEncounterDay = iVar3;
  if (0x1e < uVar1) {
    ShowShipsLog(LOG_PAGE_TAVERN);
  }
  InquireAboutVillains(INFORMANT_PATRONS,gCurrentCityIndex);
  return;
}


// ===== TradeScreen @ 0002214e

/* The exchange screen: window, then DrawTradeScreen and TradeLoop in a
   private copy of the port with the origin at the window's inner corner.
   [source: trade.c]
   ---- analysis note:
   Exchange screen: window (4,0)-(315,86) (107 high in party mode, 80 when there is no free gold
   line), framed, then draws in a copy of gThePort with the origin at the window's inner corner:
   DrawTradeScreen(mode, amounts, prices), TradeLoop(amounts, prices). Free gold (prices[0] == 0,
   amounts[0] != 0, not party mode) is paid out at once ('N gold pieces plundered!', gold10 meant to
   cap at 65535 but the 16-bit add wraps).
   Game rules, see analysis/game_rules.md */

void TradeScreen(TradeMode mode,ushort *amounts,short *prices)

{
  int iVar1;
  GrafPort **ppGVar2;
  GrafPort *pGVar3;
  GrafPort port;
  GrafPort *savedPort;
  Rect frame;
  
  gTradePartyMode = mode == TRADE_PARTY;
  frame.left = 4;
  frame.top = 0;
  frame.right = 315;
  frame.bottom = 86;
  if (gTradePartyMode) {
    frame.bottom = 107;
  }
  else if ((*prices != 0) || (*amounts == 0)) {
    frame.bottom = 80;
  }
  FillRectColor(&frame,gThePort->bkColor);
  DrawWindowFrame(&frame,9);
  StopAnimsInRect(&frame);
  InsetRect(&frame,5,7);
                    /* savedPort = gThePort; port = *gThePort (8 longs copied backwards with dbf);
                       gThePort = &port: the screen draws in a private copy of the port. */
  savedPort = gThePort;
  pGVar3 = gThePort + 1;
  ppGVar2 = &savedPort;
  iVar1 = 7;
  do {
    pGVar3 = (GrafPort *)&pGVar3[-1].portRect.right;
    ppGVar2 = ppGVar2 + -1;
    *ppGVar2 = *(GrafPort **)pGVar3;
    iVar1 = iVar1 + -1;
  } while (iVar1 != -1);
  gThePort = &port;
  SetOrigin(-frame.left,-frame.top);
  gThePort->bkColor = COLOR_BACKGROUND;
  gThePort->mode = MODE_OPAQUE;
  DrawTradeScreen(mode,amounts,prices);
  TradeLoop(amounts,prices);
  SetOrigin(0,0);
  gThePort = savedPort;
  return;
}


// ===== DrawTradeArrows @ 0002227c

/* The arrow box of one row at x 137; lastLine also draws its bottom edge.
   [source: trade.c]
   ---- analysis note:
   Draws the 2-character arrow box of one row in colour 1 at x 137, y = line * 8 + 9:
   gTradeArrowGlyphs[arrow] (font chars 0xFC 0xFD, boxed left / right arrow; DrawTradeScreen always
   passes arrow 0). With lastLine the box's bottom edge (gTradeArrowEdge, chars 0xFE 0xFF) goes on
   the next line. Restores colour 9.
   Named: draws the arrow glyphs (0x376be) of a trade row */

void DrawTradeArrows(short line,short arrow,short lastLine)

{
  gThePort->fgColor = COLOR_BLUE;
  MoveTo(137,line * 8 + 9);
  DrawText(gThePort,gTradeArrowGlyphs + (long)arrow * 2,2);
  if (lastLine != 0) {
    MoveTo(137,(line + 1) * 8 + 9);
    DrawText(gThePort,gTradeArrowEdge,2);
  }
  gThePort->fgColor = COLOR_TEXT;
  return;
}


// ===== DrawTradeScreen @ 00022312

/* WARNING: Removing unreachable block (ram,0x00022494) */
/* Column titles, the free gold line (the gold is taken at once), the row
   names, the hold line, the arrows and the button.
   [source: trade.c]
   ---- analysis note:
   Draws the exchange screen: column titles gPlayerName / CSt#29[mode] (party mode: CSt#29[4] 'Main
   party' and [2]), 'Price' column when prices[0] != 0; with free gold (gTradeNoFreeGold == 0) the
   line 'N gold pieces plundered!' is drawn, the gold added to gParty.gold10 (meant to cap at 65535,
   but the 16-bit add wraps) and amounts[0] cleared. Rows (CSt#18): Gold, Food (party: Men), Goods,
   cargo2 name, Cannon, (party: Food in days); 'Space in hold:'; arrows; the single button (CStr
   67).
   Game rules, see analysis/game_rules.md */

void DrawTradeScreen(TradeMode mode,ushort *amounts,short *prices)

{
  short sVar1;
  ulong n;
  bool hasPrices;
  int line;
  char *s;
  Rect button;
  ulong gold;
  short row;
  char text [64];
  char priceColumn;
  
  if (((*prices != 0) || (*amounts == 0)) || (gTradePartyMode)) {
    gTradeNoFreeGold = true;
  }
  else {
    gTradeNoFreeGold = false;
  }
  if (gTradeNoFreeGold == false) {
    sVar1 = 0x11;
  }
  else {
    sVar1 = 9;
  }
  MoveTo(64,sVar1);
  if (gTradePartyMode == false) {
    DrawCString(gPlayerName);
  }
  else {
    FormatIndString(text,CSTL_DIVIDE_DESTINATIONS,DD_MAIN_PARTY);
    DrawCString(text);
    mode = TRADE_LEAVE;
  }
  MoveTo(166,sVar1);
  FormatIndString(text,CSTL_DIVIDE_DESTINATIONS,mode);
  DrawCString(text);
  hasPrices = *prices != 0;
  if (hasPrices) {
    MoveTo(248,sVar1);
    FormatIndString(text,CSTL_TRADE_LABELS,TL_PRICE);
    DrawCString(text);
  }
  if (gTradeNoFreeGold == false) {
    MoveTo(6,9);
    s = text;
    n = vrmul((ulong)*amounts,10);
    NumToString(n,s);
    DrawCString(text);
    FormatIndString(text,CSTL_TRADE_LABELS,TL_PLUNDERED);
    DrawCString(text);
    gParty.gold10 = gParty.gold10 + *amounts;
    *amounts = 0;
  }
  if (gTradeNoFreeGold == false) {
    sVar1 = 0x19;
  }
  else {
    sVar1 = 0x11;
  }
  MoveTo(6,sVar1);
  gThePort->fgColor = COLOR_WATER_A;
  FormatIndString(text,CSTL_TRADE_LABELS,TL_GOLD);
  DrawCString(text);
  MoveTo(96,sVar1);
  FormatIndString(text,CSTL_TRADE_LABELS,TL_PIECES);
  DrawCString(text);
  if ((hasPrices) || (gTradePartyMode != false)) {
    MoveTo(190,sVar1);
    DrawCString(text);
  }
  gThePort->fgColor = COLOR_GREEN;
  if (gTradePartyMode == false) {
    sVar1 = TL_FOOD;
  }
  else {
    sVar1 = TL_MEN;
  }
  FormatIndString(text,CSTL_TRADE_LABELS,sVar1);
  if (gTradeNoFreeGold == false) {
    sVar1 = 3;
  }
  else {
    sVar1 = 2;
  }
  DrawTradeRowLabel(sVar1,text,(int)hasPrices,(uint)(gTradePartyMode == false));
  gThePort->fgColor = COLOR_BLUE;
  FormatIndString(text,CSTL_TRADE_LABELS,TL_GOODS);
  if (gTradeNoFreeGold == false) {
    sVar1 = 4;
  }
  else {
    sVar1 = 3;
  }
  DrawTradeRowLabel(sVar1,text,(int)hasPrices,1);
  gThePort->fgColor = COLOR_ENEMY_FLAG;
  HLock(gCargo2Name);
  if (gTradeNoFreeGold == false) {
    sVar1 = 5;
  }
  else {
    sVar1 = 4;
  }
  DrawTradeRowLabel(sVar1,*gCargo2Name,(int)hasPrices,1);
  HUnlock(gCargo2Name);
  gThePort->fgColor = COLOR_TEXT;
  FormatIndString(text,CSTL_TRADE_LABELS,TL_CANNON);
  if (gTradeNoFreeGold == false) {
    sVar1 = 6;
  }
  else {
    sVar1 = 5;
  }
  DrawTradeRowLabel(sVar1,text,(int)hasPrices,0);
  if (gTradePartyMode != false) {
    gThePort->fgColor = COLOR_GREEN;
    FormatIndString(text,CSTL_TRADE_LABELS,TL_FOOD);
    DrawTradeRowLabel(6,text,(int)hasPrices,1);
    MoveTo(96,65);
    FormatIndString(text,CSTL_TRADE_LABELS,TL_DAYS);
    DrawCString(text);
    MoveTo(190,65);
    DrawCString(text);
  }
  if (gTradePartyMode == false) {
    if (gTradeNoFreeGold == false) {
      sVar1 = 0x48;
    }
    else {
      sVar1 = 0x40;
    }
  }
  else {
    sVar1 = 0x4c;
  }
  gThePort->fgColor = COLOR_HILITE;
  MoveTo(6,sVar1);
  FormatIndString(text,CSTL_TRADE_LABELS,TL_HOLD);
  DrawCString(text);
  gThePort->fgColor = COLOR_TEXT;
  MoveTo(140,sVar1);
  FormatIndString(text,CSTL_TRADE_LABELS,TL_TONS);
  DrawCString(text);
  if (gTradePartyMode != false) {
    MoveTo(216,sVar1);
    DrawCString(text);
  }
  for (row = 3; row < 7; row = row + 1) {
    if ((gTradeNoFreeGold == false) || (gTradePartyMode != false)) {
      line = row;
    }
    else {
      line = row + -1;
    }
    DrawTradeArrows(line,0,(uint)(row == 6));
  }
  if (gTradePartyMode == false) {
    button.right = 296;
  }
  else {
    button.right = 280;
  }
  button.left = button.right + -76;
  if (gTradePartyMode == false) {
    if (gTradeNoFreeGold == false) {
      button.top = 58;
    }
    else {
      button.top = 52;
    }
  }
  else {
    button.top = 79;
  }
  button.bottom = button.top + 14;
  ShowSingleButton(&button,CSTR_CONTINUE);
  return;
}


// ===== DrawTradeRowLabel @ 00022898

/* A row's name, with "tons" after both columns and "pieces" for the price.
   [source: trade.c]
   ---- analysis note:
   Draws a row's name at x 6, y = line * 8 + 9; with units the word CSt#18[9] 'tons' after both
   columns (x 96 and 190; DrawTradeScreen passes 0 for cannon and for the men row in party mode);
   with priceColumn CSt#18[8] 'pieces' at x 256 (gold pieces per unit).
   Named: draws a trade row name and the CSt# 0x12 unit words ("tons", "pieces") */

void DrawTradeRowLabel(short line,char *label,short priceColumn,short units)

{
  char word [16];
  
  MoveTo(6,line * 8 + 9);
  DrawCString(label);
  if (units != 0) {
    MoveTo(96,line * 8 + 9);
    FormatIndString(word,CSTL_TRADE_LABELS,TL_TONS);
    DrawCString(word);
    MoveTo(190,line * 8 + 9);
    DrawCString(word);
  }
  if (priceColumn != 0) {
    MoveTo(256,line * 8 + 9);
    FormatIndString(word,CSTL_TRADE_LABELS,TL_PIECES);
    DrawCString(word);
  }
  return;
}


// ===== TradeLoop @ 00022964

/* WARNING: Removing unreachable block (ram,0x00022f56) */
/* WARNING: Removing unreachable block (ram,0x00022c14) */
/* The exchange: holding the mouse on an arrow moves one unit at a time
   (faster and faster), a click moves as much as gold, stock and hold
   allow. The button stores the result in gParty.
   [source: trade.c]
   ---- analysis note:
   Exchange loop. have[] = the player's side (gParty food / crew, goods, cargo2, cannon / 2);
   holdFree = fleetPoints * 10 - goods - cargo2 - cannon / 2 - food. Mouse on a row's arrows
   (TradeHitTest): left arrow takes one unit from the other side (needs price <= gold10, stock,
   holdFree > 0; party mode: food not below its start), right arrow gives one back (needs the other
   side's gold, and in party mode amounts[6] free hold); holding repeats with a delay falling from
   20 VBLs, a single click moves the maximum. Gold moves with the price. The single button ends it:
   gParty food / goods / cargo2 / cannon are stored (capped 255) and amounts[0] = the other side's
   gold (party mode: prices[6] = holdFree).
   Game rules, see analysis/game_rules.md */

void TradeLoop(ushort *amounts,short *prices)

{
  uint uVar1;
  long lVar2;
  ulong uVar3;
  bool bVar4;
  short sVar5;
  uint uVar6;
  uint uVar7;
  ushort uVar8;
  Point where;
  ulong until;
  short changed;
  short repeatDelay;
  short dir;
  short row;
  ushort otherGold;
  ushort have [6];
  short holdFree;
  
  otherGold = *amounts;
  uVar1 = amounts[5];
  have[2] = (ushort)gParty.goodsTons;
  have[3] = (ushort)gParty.cargo2Tons;
  have[4] = (ushort)(gParty.cannon >> 1);
  if (gTradePartyMode) {
    have[1] = gParty.crew;
    have[5] = (ushort)gParty.foodTons;
  }
  else {
    have[1] = (ushort)gParty.foodTons;
  }
  holdFree = ((((uint)gParty.fleetPoints * 10 - have[2]) - have[3]) - have[4]) -
             (uint)gParty.foodTons;
  do {
    DrawTradeGold(gParty.gold10,otherGold);
    do {
      DrawTradeAllValues(have,amounts,prices,holdFree);
LAB_00022a16:
      do {
        repeatDelay = 0x14;
        GetNextEventHotkeys(-1,&gEvent);
        where = gEvent.where;
        LocalToGlobal(&where);
        if (gEvent.what != MOUSE_DOWN) {
          if (gEvent.what != RIGHT_DOWN) goto LAB_00022a16;
        }
        if (((gEvent.what == MOUSE_DOWN) && (sVar5 = PtInSingleButton(where), sVar5 != 0)) &&
           (sVar5 = TrackSingleButton(where), sVar5 != 0)) {
          if (gTradePartyMode == false) {
            uVar8 = have[1];
          }
          else {
            uVar8 = have[5];
          }
          if ((int)uVar8 < 0x100) {
            if (gTradePartyMode == false) {
              uVar8 = have[1];
            }
            else {
              uVar8 = have[5];
            }
          }
          else {
            uVar8 = 0xff;
          }
          gParty.foodTons = (byte)uVar8;
          if ((int)have[2] < 0x100) {
            uVar8 = have[2];
          }
          else {
            uVar8 = 0xff;
          }
          gParty.goodsTons = (byte)uVar8;
          if ((int)have[3] < 0x100) {
            uVar8 = have[3];
          }
          else {
            uVar8 = 0xff;
          }
          gParty.cargo2Tons = (byte)uVar8;
          if ((int)(have[4] * 2) < 0x100) {
            gParty.cannon = (byte)(have[4] << 1);
          }
          else {
            gParty.cannon = 0xff;
          }
          if (gTradePartyMode == false) {
            *amounts = otherGold;
          }
          else {
            prices[6] = holdFree;
          }
          MaybeDisposeSingleButton();
          return;
        }
        TradeHitTest(&row,&dir);
        if (gEvent.what == MOUSE_DOWN) {
          while (sVar5 = WaitMouseUp(), sVar5 != 0) {
            AnimateScenes();
            if (dir != 0) {
              bVar4 = false;
              if ((((dir < 0) && ((uint)prices[row] <= gParty.gold10)) &&
                  ((amounts[row] != 0 && (0 < holdFree)))) && ((row != 5 || (uVar1 < amounts[5]))))
              {
                have[row] = have[row] + 1;
                amounts[row] = amounts[row] - 1;
                gParty.gold10 = gParty.gold10 - prices[row];
                otherGold = prices[row] + otherGold;
                holdFree = holdFree + -1;
                if (gTradePartyMode != false) {
                  amounts[6] = amounts[6] + 1;
                }
                bVar4 = true;
              }
              if ((((0 < dir) && (0 < (int)have[row])) && ((uint)prices[row] <= otherGold)) &&
                 ((gTradePartyMode == false || (amounts[6] != 0)))) {
                have[row] = have[row] - 1;
                amounts[row] = amounts[row] + 1;
                if (prices[row] != 0) {
                  gParty.gold10 = gParty.gold10 + prices[row];
                }
                otherGold = otherGold - prices[row];
                holdFree = holdFree + 1;
                if (gTradePartyMode != false) {
                  amounts[6] = amounts[6] - 1;
                }
                bVar4 = true;
              }
              if (bVar4) {
                if (gTradePartyMode == false) {
                  DrawTradeGold(gParty.gold10,otherGold);
                }
                DrawTradeAllValues(have,amounts,prices,holdFree);
              }
              if (repeatDelay != 0) {
                repeatDelay = repeatDelay + -1;
              }
              lVar2 = gVblCount;
              while (uVar3 = gVblCount, uVar3 < (ulong)(repeatDelay + lVar2)) {
                AnimateScenes();
              }
            }
          }
          goto LAB_00022a16;
        }
      } while (dir == 0);
      if ((((dir < 0) && ((uint)prices[row] <= gParty.gold10)) &&
          ((amounts[row] != 0 && (0 < holdFree)))) && ((row != 5 || (uVar1 < amounts[5])))) {
        if ((uint)holdFree < amounts[row]) {
          uVar6 = holdFree;
        }
        else {
          uVar6 = amounts[row];
        }
        if (prices[row] == 0) {
          uVar7 = uVar6;
        }
        else {
          uVar7 = gParty.gold10 / (uint)prices[row];
        }
        if ((int)uVar7 < (int)uVar6) {
          uVar6 = uVar7;
        }
        have[row] = uVar6 + have[row];
        amounts[row] = amounts[row] - uVar6;
        gParty.gold10 = gParty.gold10 - uVar6 * prices[row];
        otherGold = uVar6 * prices[row] + otherGold;
        holdFree = holdFree - uVar6;
        if (gTradePartyMode != false) {
          amounts[6] = uVar6 + amounts[6];
        }
      }
      if ((((0 < dir) && (0 < (int)have[row])) && ((uint)prices[row] <= otherGold)) &&
         ((gTradePartyMode == false || (amounts[6] != 0)))) {
        if ((gTradePartyMode == false) || (have[row] < amounts[6])) {
          uVar6 = have[row];
        }
        else {
          uVar6 = amounts[6];
        }
        if (prices[row] == 0) {
          uVar7 = uVar6;
        }
        else {
          uVar7 = otherGold / (uint)prices[row];
        }
        if ((int)uVar7 < (int)uVar6) {
          uVar6 = uVar7;
        }
        have[row] = have[row] - uVar6;
        amounts[row] = uVar6 + amounts[row];
        if (prices[row] != 0) {
          gParty.gold10 = gParty.gold10 + uVar6 * prices[row];
        }
        otherGold = otherGold - uVar6 * prices[row];
        holdFree = uVar6 + holdFree;
        if (gTradePartyMode != false) {
          amounts[6] = amounts[6] - uVar6;
        }
      }
    } while (gTradePartyMode != false);
  } while( true );
}


// ===== TradeHitTest @ 00023054

/* The arrow under the mouse: *row 1-4 (party mode 2-5), *dir -1 on the
   left half (take), +1 on the right (give); 0 and 0 when none.
   [source: trade.c]
   ---- analysis note:
   Hit test of the arrow column x 138..151 for rows 1..4 (y = (r + 2) * 8 + 5, or (r + 1) * 8 + 5
   when there is no free-gold line and not party mode, matching DrawTradeRowValues). *row = the row
   (party mode +1: 2 goods .. 5 food, so the crew row cannot be traded), *dir = -1 on the left 8
   pixels (take from the other side), +1 on the right (give). Returns *dir, or 0 when no row is hit
   (*row = *dir = 0).
   Named: maps the mouse position to a trade row (1..4/5) and side (-1 buy / +1 sell) */

short TradeHitTest(short *row,short *dir)

{
  short sVar1;
  int r;
  Rect arrowRect;
  Point mouse;
  int line;
  
  GetMouse(&mouse);
  arrowRect.left = 138;
  sVar1 = 0x98;
  arrowRect.right = 152;
  *dir = 0;
  *row = 0;
  r = 1;
  while( true ) {
    if (4 < r) {
      return sVar1;
    }
    if ((gTradeNoFreeGold == false) || (gTradePartyMode != false)) {
      line = r + 2;
    }
    else {
      line = r + 1;
    }
    arrowRect.top = line * 8 + 5;
    arrowRect.bottom = line * 8 + 11;
    sVar1 = PtInRect(mouse,&arrowRect);
    if (sVar1 != 0) break;
    r = r + 1;
    sVar1 = 0;
  }
  if (gTradePartyMode != false) {
    r = r + 1;
  }
  *row = r;
  if (mouse.h < arrowRect.left + 8) {
    sVar1 = -1;
  }
  else {
    sVar1 = 1;
  }
  *dir = sVar1;
  return sVar1;
}


// ===== DrawTradeGold @ 0002310a

/* The two gold amounts (in gold / 10, shown with a trailing 0).
   [source: trade.c]
   ---- analysis note:
   Draws both gold amounts, 6 characters each (FormatUnsigned6 puts a fixed '0' in the last place,
   so gold10 shows as gold): playerGold at x 46, otherGold at x 140, y 25 (17 without the free-gold
   line).
   Named: draws the two gold amounts (6-digit padded) */

void DrawTradeGold(ushort playerGold,ushort otherGold)

{
  short y;
  char text [6];
  
  if (gTradeNoFreeGold) {
    y = 17;
  }
  else {
    y = 25;
  }
  FormatUnsigned6(playerGold,text);
  MoveTo(46,y);
  DrawText(gThePort,text,6);
  FormatUnsigned6(otherGold,text);
  MoveTo(140,y);
  DrawText(gThePort,text,6);
  return;
}


// ===== DrawTradeRowValues @ 00023194

/* The two stock numbers of a row, and the price if there are prices.
   [source: trade.c]
   ---- analysis note:
   Draws one row's numbers on y = (line + 2) * 8 + 9 (4 digits, FormatSigned4): have at x 62, other
   at x 156 and, when prices != NULL and prices[0] != 0, the price prices[line + 1] * 10 (gold10 ->
   gold) at x 222. prices[line + 1] is only the right row without the free-gold line, which never
   coexists with prices (free gold needs prices[0] == 0).
   Named: draws the two quantities of a row (and the price column) */

void DrawTradeRowValues(short line,short have,short other,short *prices)

{
  char text [8];
  
  FormatSigned4(have,text);
  MoveTo(62,(line + 2) * 8 + 9);
  DrawText(gThePort,text,4);
  FormatSigned4(other,text);
  MoveTo(156,(line + 2) * 8 + 9);
  DrawText(gThePort,text,4);
  if ((prices != (short *)0x0) && (*prices != 0)) {
    FormatSigned4(prices[line + 1] * 10,text);
    MoveTo(222,(line + 2) * 8 + 9);
    DrawText(gThePort,text,4);
  }
  return;
}


// ===== DrawTradeAllValues @ 00023284

/* All rows (cannon counted in pairs internally, shown singly), in party
   mode the food in days for each side, and the free hold.
   [source: trade.c]
   ---- analysis note:
   Redraws the numbers: rows 1..4 (party mode 1..5) via DrawTradeRowValues (cannon pairs doubled for
   the display and halved again), on line row - 1 unless the free-gold line is shown. Party mode
   adds line 5 = food in days, food * 256 / crew for both parties (amounts[1] = the other party's
   crew), and the other party's free hold amounts[6] at x 180. holdFree is drawn at x 104 on the
   'Space in hold:' line (y 72, 64 without the free-gold line, 76 in party mode).
   Named: redraws all quantities, crew/morale row and the hold space */

void DrawTradeAllValues(ushort *have,ushort *amounts,short *prices,short holdFree)

{
  int rowEnd;
  short y;
  int r;
  int line;
  char text [8];
  
  if (gTradePartyMode) {
    rowEnd = 6;
  }
  else {
    rowEnd = 5;
  }
  have[4] = have[4] << 1;
  amounts[4] = amounts[4] << 1;
  for (r = 1; r < rowEnd; r = r + 1) {
    if (gTradeNoFreeGold == false) {
      line = r;
    }
    else {
      line = r + -1;
    }
    DrawTradeRowValues(line,have[r],amounts[r],prices);
  }
  if (gTradePartyMode != false) {
    DrawTradeRowValues(5,(have[5] << 8) / gParty.crew,(amounts[5] << 8) / amounts[1],(short *)0x0);
  }
  have[4] = have[4] >> 1;
  amounts[4] = amounts[4] >> 1;
  FormatSigned4(holdFree,text);
  if (gTradePartyMode == false) {
    if (gTradeNoFreeGold == false) {
      y = 72;
    }
    else {
      y = 64;
    }
  }
  else {
    y = 76;
  }
  MoveTo(104,y);
  DrawText(gThePort,text,4);
  if (gTradePartyMode != false) {
    FormatSigned4(amounts[6],text);
    MoveTo(180,y);
    DrawText(gThePort,text,4);
  }
  return;
}


// ===== FormatUnsigned6 @ 000233ee

/* n as 5 digits and a trailing 0, right-aligned in 6 characters.
   [source: trade.c]
   ---- analysis note:
   Writes value into buf as exactly 6 characters, no terminator: buf[5] is always '0' (so a gold10
   value reads as gold), the digits of value go right-aligned into buf[0..4], the rest is filled
   with 0xCA (blank glyph). value 0 gives '     0'.
   Named: formats an unsigned number into 6 chars right-aligned, blank-padded (0xca) */

void FormatUnsigned6(ushort value,char *buf)

{
  char *p;
  
  buf[5] = '0';
  p = buf + 4;
  for (; value != 0; value = value / 10) {
    *p = (char)(value % 10) + '0';
    p = p + -1;
  }
  for (; buf <= p; p = p + -1) {
    *p = -0x36;
  }
  return;
}


// ===== FormatSigned4 @ 0002344a

/* n (clamped to -999..9999) right-aligned in 4 characters.
   [source: trade.c]
   ---- analysis note:
   Writes value into buf as exactly 4 characters, no terminator: right-aligned digits, '-' before
   negative numbers, blanks (0xCA) in front. Values above 9999 show as 9999, below -999 as -999.
   Named: formats a signed number (clamped to 9999/-999) into 4 chars, blank-padded */

void FormatSigned4(short value,char *buf)

{
  char *pcVar1;
  char *pcVar2;
  char *pcVar3;
  int magnitude;
  
  pcVar2 = buf + 3;
  if (value < 0) {
    magnitude = -value;
  }
  else {
    magnitude = value;
  }
  if (value < 10000) {
    if (value < -999) {
      magnitude = 999;
    }
  }
  else {
    magnitude = 9999;
  }
  do {
    pcVar1 = pcVar2;
    pcVar2 = pcVar1 + -1;
    *pcVar1 = (char)((long)magnitude % 10) + '0';
    magnitude = magnitude / 10;
  } while (magnitude != 0);
  pcVar3 = pcVar2;
  if (value < 0) {
    pcVar3 = pcVar1 + -2;
    *pcVar2 = '-';
  }
  for (; buf <= pcVar3; pcVar3 = pcVar3 + -1) {
    *pcVar3 = -0x36;
  }
  return;
}


// ===== AnimateScenes @ 000234da

/* Steps the scene animations, at most every 6th VBL: each running group
   advances by its speed and runs one script step per 256.
   [source: anim.c]
   ---- analysis note:
   Steps the scene animations; called from the wait / input loops (GetNextEventHotkeys,
   WaitClickToContinue, TrackButton, TradeLoop, LoadResourceNoPurge, MonthlyUpdate, ...) so scenes
   keep moving behind dialogs. Only when gAnimsRunning and gVblCount > gAnimLastTick + 5, i.e. at
   most every 6th VBL: for each of the gAnimGroupCount groups with running == 1, accum += speed;
   when accum passes 255 it drops by 256 and one RunAnimScript(group) step runs (speed 256 = one
   step per tick). Then gAnimLastTick = gVblCount. */

void AnimateScenes(void)

{
  ulong uVar1;
  int i;
  AnimGroup *group;
  
  if ((gAnimsRunning) && (uVar1 = gVblCount, gAnimLastTick + 5U < uVar1)) {
    group = gAnimGroups;
    for (i = 0; i < gAnimGroupCount; i = i + 1) {
      if ((group->running == 1) && (group->accum = group->speed + group->accum, 0xff < group->accum)
         ) {
        group->accum = group->accum - 0x100;
        RunAnimScript(group);
      }
      group = group + 1;
    }
    gAnimLastTick = gVblCount;
  }
  return;
}


// ===== RunAnimScript @ 0002354e

/* One step of group's script, up to the next frame drawn:
     N  repeat the next command N times
     a-z draw frame (letter & 31) - 1 and end the step
     (  pick one of the '|'-separated alternatives at random; ":N" gives
     an alternative the weight N
     | ) end of the alternative (repeats the group while its count runs)
     > < scroll the image right / left, _ ^ down / up (one pixel, wrapping)
     NUL start again
   [source: anim.c]
   ---- analysis note:
   One animation step of group: interprets group->script from the current position until one frame
   is drawn. A pending repeat (repeat[level] > 0) re-runs the command at pos[level], else it
   continues at pos[level] + 1. Digits N set repeat[level] = N - 1 for the next command; a letter
   draws frame (c & 0x1F) - 1 (DrawAnimFrame) and ends the step; other characters go through
   gAnimCmdTable: '(' picks a weighted random alternative ('|' separated, ':N' weights), '|' / ')'
   close it (repeating the group while repeat[level] > 0), '>' '<' scroll H, '_' '^' scroll V, NUL
   restarts the script, anything else is ignored. See ApplyAnimScript.java and the AnimCmd_* labels.
    */

void RunAnimScript(AnimGroup *group)

{
  char *script;
  ulong uVar1;
  uint uVar2;
  int n;
  int level;
  uint scan;
  uint pos;
  AnimCmd *entry;
  short total;
  char c;
  byte cmdPos;
  bool drawn;
  
  level = group->level;
  drawn = false;
  script = group->script;
  if (group->repeat[level] == 0) {
    pos = group->pos[level] + 1;
    goto LAB_00023582;
  }
  group->repeat[level] = group->repeat[level] - 1;
  pos = (uint)group->pos[level];
  while (!drawn) {
    uVar2 = pos + 1;
    c = script[(int)pos];
    if ((__ctype[(int)c] & 8) == 0) {
      cmdPos = (byte)pos;
      pos = uVar2;
      if ((__ctype[(int)c] & 3) == 0) {
                    /* Not a digit or letter: look the character up in gAnimCmdTable (10 entries,
                       the last is the default 'ignore') and jmp to its handler (AnimCmd_*); the
                       switch cases are the handler addresses (JumpTable override,
                       ApplyPointerAndSwitchFixes.java). */
        entry = gAnimCmdTable;
        n = 9;
        while (((int)c != entry->ch && (n = n + -1, n != -1))) {
          entry = entry + 1;
        }
                    /* WARNING: Switch is manually overridden */
        switch(entry->handler) {
        case (void *)0x2365c:
                    /* ':N': skip the digits (the weight is only read by '(') */
          while ((__ctype[(byte)script[(int)pos]] & 8) != 0) {
            pos = pos + 1;
          }
          break;
        case (void *)0x2367e:
                    /* '>': scrollH - 1, wrapping to width - 1 */
          group->scrollH = group->scrollH + -1;
          if (group->scrollH == -1) {
            group->scrollH = group->width + -1;
          }
          break;
        case (void *)0x2369c:
                    /* '<': scrollH + 1, wrapping to 0 at width */
          group->scrollH = group->scrollH + 1;
          if (group->scrollH == group->width) {
            group->scrollH = 0;
          }
          break;
        case (void *)0x236b4:
                    /* '_': scrollV - 1, wrapping to height - 1 */
          group->scrollV = group->scrollV + -1;
          if (group->scrollV == -1) {
            group->scrollV = group->height + -1;
          }
          break;
        case (void *)0x236d2:
                    /* '^': scrollV + 1, wrapping to 0 at height */
          group->scrollV = group->scrollV + 1;
          if (group->scrollV == group->height) {
            group->scrollV = 0;
          }
          break;
        case (void *)0x236ea:
                    /* '(': pos[level] = this '(' and level + 1; weights: total = 1 + per '|' 1 +
                       per ':N' N - 1 (nested groups skipped); r = XbiosRandom % total; then walk
                       the alternatives subtracting the same amounts until r <= 0 and continue there
                        */
          group->pos[level] = cmdPos;
          total = 1;
          while (script[(int)pos] != ')') {
            scan = pos + 1;
                    /* gAnimWeightTable: '(' skip a nested group, ':N' weight N - 1 more, '|' one
                       more alternative, default next char */
            entry = gAnimWeightTable;
            n = 3;
            while (((int)script[(int)pos] != entry->ch && (n = n + -1, n != -1))) {
              entry = entry + 1;
            }
            pos = scan;
                    /* WARNING: Switch is manually overridden */
            switch(entry->handler) {
            case (void *)0x2373a:
              total = total + 1;
              break;
            case (void *)0x23740:
              pos = SkipAnimParens(script,scan);
              break;
            case (void *)0x23750:
              n = 0;
              while ((__ctype[(byte)script[(int)scan]] & 8) != 0) {
                n = (uint)(byte)script[(int)scan] + n * 10 + -0x30;
                scan = scan + 1;
              }
              total = n + -1 + total;
              pos = scan;
            }
          }
          if (total == 0) {
            total = 0;
          }
          else {
            uVar1 = XbiosRandom();
            total = (short)((uVar1 & 0xffff) % (ulong)(uint)total);
          }
          while (0 < total) {
            pos = uVar2 + 1;
                    /* gAnimPickTable: '(' skip a nested group, ':N' r -= N - 1, '|' r -= 1, default
                       next char */
            entry = gAnimPickTable;
            n = 3;
            while (((int)script[(int)uVar2] != entry->ch && (n = n + -1, n != -1))) {
              entry = entry + 1;
            }
            uVar2 = pos;
                    /* WARNING: Switch is manually overridden */
            switch(entry->handler) {
            case (void *)0x237ec:
              total = total + -1;
              break;
            case (void *)0x237f2:
              uVar2 = SkipAnimParens(script,pos);
              break;
            case (void *)0x23802:
              n = 0;
              while ((__ctype[(byte)script[(int)pos]] & 8) != 0) {
                n = (uint)(byte)script[(int)pos] + n * 10 + -0x30;
                pos = pos + 1;
              }
              total = total - (n + -1);
              uVar2 = pos;
            }
          }
          level = level + 1;
          pos = uVar2;
          break;
        case (void *)0x2384e:
                    /* ')' or '|': level - 1; repeat[level] == 0 -> continue after the matching ')'
                       (SkipAnimParens from pos[level] + 1); else repeat - 1 and back to pos[level]
                       (the '('), choosing again */
          level = level + -1;
          if (group->repeat[level] == 0) {
            pos = SkipAnimParens(script,group->pos[level] + 1);
          }
          else {
            group->repeat[level] = group->repeat[level] - 1;
            pos = (uint)group->pos[level];
          }
LAB_00023582:
          break;
        case (void *)0x2387c:
                    /* NUL: end of script - level 0, pos[0] = 0, repeat[0] = 0, restart at 0 */
          group->pos[0] = 0;
          group->repeat[0] = 0;
          level = 0;
          pos = 0;
        }
      }
      else {
        DrawAnimFrame(group,((int)c & 0x1fU) - 1);
        group->pos[level] = cmdPos;
        drawn = true;
      }
    }
    else {
      while ((__ctype[(byte)script[(int)uVar2]] & 8) != 0) {
        c = script[(int)uVar2] + (c + -0x30) * '\n';
        uVar2 = uVar2 + 1;
      }
      group->repeat[level] = c - 0x31;
      pos = uVar2;
    }
  }
  group->level = level;
  return;
}


// ===== DrawAnimFrame @ 00023898

/* Draws frame of group at its box. A scrolled frame is shown rotated with
   wrap-around, in four pieces.
   [source: anim.c]
   ---- analysis note:
   Draws frame number frame of group (gAnimFrames[group->firstFrame + frame]; script letter 'a' = 0,
   not range-checked) into gThePort at the group's box: x + gScenePosH, y + gScenePosV, width x
   height. Not scrolled: one CopyBits of the whole box. Scrolled by (scrollH, scrollV): the frame is
   shown rotated with wrap-around in both directions - source (scrollH, scrollV)..(width, height)
   goes to the box's top-left, the wrapped parts fill the right strip (source x 0..scrollH), the
   bottom strip (source y 0..scrollV) and the bottom-right corner (source 0,0, scrollH x scrollV);
   four CopyBits calls in all. */

void DrawAnimFrame(AnimGroup *group,short frame)

{
  BitMap *src;
  int dstH;
  int dstV;
  GrafPort *dst;
  short srcH;
  short srcV;
  short width;
  short height;
  
  dst = gThePort;
  src = gAnimFrames[group->firstFrame + frame];
  dstH = group->x + gScenePosH;
  dstV = group->y + gScenePosV;
  if ((group->scrollH == 0) && (group->scrollV == 0)) {
    height = group->height;
    width = group->width;
    srcV = 0;
    srcH = 0;
  }
  else {
    CopyBits(src,0,0,&gThePort->portBits,(dstH + group->width) - group->scrollH,
             (dstV + group->height) - group->scrollV,group->scrollH,group->scrollV);
    CopyBits(src,group->scrollH,0,&dst->portBits,dstH,(dstV + group->height) - group->scrollV,
             group->width - group->scrollH,group->scrollV);
    CopyBits(src,0,group->scrollV,&dst->portBits,(dstH + group->width) - group->scrollH,dstV,
             group->scrollH,group->height - group->scrollV);
    height = group->height - group->scrollV;
    width = group->width - group->scrollH;
    srcV = group->scrollV;
    srcH = group->scrollH;
  }
  CopyBits(src,srcH,srcV,&dst->portBits,dstH,dstV,width,height);
  return;
}


// ===== SkipAnimParens @ 000239ea

/* Returns the index after the ')' that matches the '(' before pos.
   [source: anim.c]
   ---- analysis note:
   Named: returns the index after the matching ')' in an Anim script */

short SkipAnimParens(char *script,short pos)

{
  int iVar1;
  
  iVar1 = 1;
  do {
    if (script[pos] == '(') {
      iVar1 = iVar1 + 1;
    }
    else if (script[pos] == ')') {
      iVar1 = iVar1 + -1;
    }
    pos = pos + 1;
  } while (0 < iVar1);
  return pos;
}


// ===== LoadAnimPicture @ 00023a26

/* Loads scene picture id into the picture buffer and shows it in *frame
   (twice, side by side, for the two-panel pictures). Any failure returns
   early, with whatever was set so far.
   [source: picture.c]
   ---- analysis note:
   Loads and shows scene picture id in *frame. InitAnimBuffer; GetResource('Anim', id) (LoadResource
   if purged); LZW_Decompress into the sprite offscreen bitmap's memory; on success: gScenePosH/V =
   frame->left/top + 5, gAnimsRunning = 1, copies the 0x2E-byte AnimResourceHeader,
   gSceneWidth/Height = its width/height, sets the 16 hardware colours from hdr.palette (XBIOS 7
   Setcolor, & 0x777), LoadPalC(id, variantA, variantB), gAnimMaxGroupFrames = hdr.maxGroupFrames,
   gAnimGroupCount = hdr.groupCount. Decodes the background (DecodePackBitsPlanarBitmap) into
   gAnimFrames[0]; for each group ParseAnimGroupHeader fills gAnimGroups[i] and its frames go to
   gAnimFrames[firstFrame..] (gAnimFrameCount = 1 + all frames). Then fills and frames *frame and
   copies the background in at gScenePosH/V, a second time 144 px further right when twoPanels. Any
   failure (no resource, LZW error, a decode or a group failing) returns early, leaving whatever was
   set so far. */

void LoadAnimPicture(AnimId id,short twoPanels,short variantA,short variantB,Rect *frame)

{
  AnimResource **res;
  Size srcLen;
  short sVar2;
  BitMap *pBVar1;
  uint uVar3;
  int i;
  AnimGroup *group;
  uint auStackY_10172 [128];
  uint auStackY_10072 [32616];
  ushort frameOffsets [128];
  uint groupOffsets [31];
  uint frames;
  AnimResourceHeader hdr;
  uchar *data;
  
  InitAnimBuffer();
  res = (AnimResource **)GetResource(RT_ANIM,id);
  if (res != (AnimResource **)0x0) {
    if (*res == (AnimResource *)0x0) {
      LoadResource((Handle)res);
    }
    data = (uchar *)(*gSpriteOffscreen)->baseAddr;
    srcLen = GetHandleSize((Handle)res);
    sVar2 = LZW_Decompress((*res)->lzw,data,srcLen);
    if (sVar2 == 0) {
      gScenePosH = frame->left + 5;
      gScenePosV = frame->top + 5;
      gAnimsRunning = true;
      BlockMove(data,&hdr,0x2e);
      gSceneWidth = hdr.width;
      gSceneHeight = hdr.height;
                    /* XBIOS 7 Setcolor(i, hdr.palette[i] & 0x777) for the 16 colours (shown as a
                       Setcolor call through the XBIOS stub, ApplyXbiosStubs.java). */
      for (i = 0; i < 0x10; i = i + 1) {
        Setcolor(i,*(uint *)(hdr.magic + (long)(i + 4) * 2) & 0x777);
      }
      LoadPalC(id,variantA,variantB);
      gAnimMaxGroupFrames = hdr.maxGroupFrames;
      gAnimGroupCount = hdr.groupCount;
      BlockMove(data + 0x2e,groupOffsets,(long)(int)hdr.groupCount << 1);
      gAnimFrames[0] =
           DecodePackBitsPlanarBitmap(data + hdr.backgroundOffset,gSceneWidth,gSceneHeight);
      if (gAnimFrames[0] != (BitMap *)0x0) {
        sVar2 = 1;
        group = gAnimGroups;
        for (i = 0; i < gAnimGroupCount; i = i + 1) {
          frames = ParseAnimGroupHeader(data + groupOffsets[i],group,frameOffsets);
          if (frames == 0) {
            return;
          }
          group->firstFrame = sVar2;
          for (uVar3 = 1; uVar3 <= frames; uVar3 = uVar3 + 1) {
            pBVar1 = DecodePackBitsPlanarBitmap
                               (data + frameOffsets[(int)(uVar3 - 1)],group->width,group->height);
            gAnimFrames[sVar2] = pBVar1;
            if (pBVar1 == (BitMap *)0x0) {
              return;
            }
            sVar2 = sVar2 + 1;
          }
          group = group + 1;
        }
        gAnimFrameCount = sVar2;
        FillRectColor(frame,gThePort->bkColor);
        DrawWindowFrame(frame,9);
        CopyBits(gAnimFrames[0],0,0,&gThePort->portBits,gScenePosH,gScenePosV,gSceneWidth,
                 gSceneHeight);
        if (twoPanels != 0) {
          CopyBits(gAnimFrames[0],0,0,&gThePort->portBits,gScenePosH + 144,gScenePosV,gSceneWidth,
                   gSceneHeight);
        }
      }
    }
  }
  return;
}


// ===== DecodePackBitsPlanarBitmap @ 00023cca

/* Decodes a planar PackBits picture into a new bitmap: per row, the four
   plane rows are unpacked and then interleaved word by word into the ST
   layout. src is read through a 256-byte window. Returns 0 when the bitmap
   cannot be allocated or a row is corrupt.
   [source: picture.c]
   ---- analysis note:
   Decodes a planar PackBits picture (scene background or animation frame) into a new bitmap from
   AllocBitmap(width, height). Per row: 4 plane rows of planeBytes = rowBytes / 4 each are unpacked
   (UnpackBitsRow) into planeRows[4][40], reading src through a 256-byte window that is refilled
   when fewer than maxPacked = planeBytes + ceil(planeBytes / 128) bytes remain (the unread rest
   moved to the front, topped up from src); then the planes are interleaved word by word into the ST
   layout (plane 0..3 words of each 16-pixel group). planeRows limits width to 320 pixels; nothing
   checks it. Returns the BitMap, or NULL when AllocBitmap gives NULL (only after a failed NewPtr -
   a full picture buffer is not detected) or a row is corrupt; the block of a corrupt picture stays
   allocated until the next InitAnimBuffer. Callers: LoadAnimPicture (background and every group
   frame). */

BitMap * DecodePackBitsPlanarBitmap(uchar *src,short width,short height)

{
  int used;
  short err;
  int srcAvail;
  int i;
  int y;
  Ptr dst;
  Ptr dstPlane3;
  undefined2 auStackY_101b8 [20];
  undefined2 auStackY_10190 [20];
  undefined2 auStackY_10168 [20];
  undefined2 auStackY_10140 [32692];
  uchar planeRows [160];
  uchar *rowOut;
  BitMap *bm;
  uchar window [256];
  uchar *in;
  long maxPacked;
  int refill;
  int planeBytes;
  
  bm = AllocBitmap(width,height);
  if (bm == (BitMap *)0x0) {
LAB_00023ce8:
    bm = (BitMap *)0x0;
  }
  else {
    planeBytes = bm->rowBytes >> 2;
    maxPacked = (long)(planeBytes + (planeBytes + 0x7f >> 7));
    dst = bm->baseAddr;
                    /* in = &in: the cursor sits right after the 256-byte window on the stack, so
                       this is the window's end - it starts empty and the first row refills it
                       (unread bytes moved to the front, topped up from src) */
    in = (uchar *)&in;
    for (y = 0; y < height; y = y + 1) {
      for (i = 0; i < 4; i = i + 1) {
        rowOut = planeRows + (long)i * 0x28;
        used = (int)in - (int)window;
        srcAvail = 0x100 - used;
        if (srcAvail < maxPacked) {
          BlockMove(in,window,(long)srcAvail);
          BlockMove(src,window + srcAvail,(long)used);
          src = src + used;
          in = window;
          srcAvail = used + srcAvail;
          refill = used;
        }
        err = UnpackBitsRow(&in,&rowOut,srcAvail,planeBytes);
        if (err != 0) goto LAB_00023ce8;
      }
      for (i = 0; i < planeBytes / 2; i = i + 1) {
        *(undefined2 *)dst = *(undefined2 *)(planeRows + (long)i * 2);
        *(undefined2 *)(dst + 2) = *(undefined2 *)(planeRows + (long)i * 2 + 0x28);
        dstPlane3 = dst + 6;
        *(undefined2 *)(dst + 4) = *(undefined2 *)(planeRows + (long)i * 2 + 0x50);
        dst = dst + 8;
        *(undefined2 *)dstPlane3 = *(undefined2 *)(planeRows + (long)i * 2 + 0x78);
      }
    }
  }
  return bm;
}


// ===== ParseAnimGroupHeader @ 00023e3e

/* Fills group from the group header at src (box, speed, the script as a
   Pascal string padded to even length) and copies the frame offsets that
   follow. Returns the number of frames.
   [source: picture.c]
   ---- analysis note:
   Fills group from the AnimGroupHeader at src (12 bytes: frameCount, width, height, x, y, speed):
   copies the box and speed, sets running = 1 and clears scroll, accum, firstFrame (LoadAnimPicture
   sets it afterwards), unused14, level and pos[0]. repeat[0] = 1 makes the first RunAnimScript step
   re-run position 0 instead of starting at 1. The script is the Pascal string at src + 12: len
   bytes are copied to group->script (one more when len is even, the pad byte) and terminated at
   script[len]; len is not checked against the 252-byte buffer: len 254 / 255 spills up to 4 bytes
   into the next group's x / y. The frameCount offset words that follow (at src + 13 + len, rounded
   so the string ends on an even address) go to frameOffsets. Returns frameCount; 0 makes
   LoadAnimPicture stop. */

short ParseAnimGroupHeader(uchar *src,AnimGroup *group,ushort *frameOffsets)

{
  AnimGroupHeader hdr;
  byte scriptLen;
  
  BlockMove(src,&hdr,0xc);
  group->width = hdr.width;
  group->height = hdr.height;
  group->x = hdr.x;
  group->y = hdr.y;
  group->speed = hdr.speed;
  group->running = 1;
  group->scrollH = 0;
  group->scrollV = 0;
  group->accum = 0;
  group->firstFrame = 0;
  group->unused14 = 0;
  group->level = 0;
  group->repeat[0] = 1;
  group->pos[0] = 0;
  scriptLen = src[0xc];
  BlockMove(src + 0xd,group->script,(ulong)((uint)((scriptLen & 1) == 0) + (uint)scriptLen));
  group->script[(int)(uint)scriptLen] = '\0';
  BlockMove(src + 0xd + (int)((uint)scriptLen + (uint)((scriptLen & 1) == 0)),frameOffsets,
            (ulong)hdr.frameCount << 1);
  return hdr.frameCount;
}


// ===== InitAnimBuffer @ 00023f28

/* Resets the picture buffer, which frees every bitmap at once. The buffer
   itself is allocated on the first call.
   [source: picture.c]
   ---- analysis note:
   Resets the picture / animation buffer. On the first call (gAnimBufAllocated == 0) it allocates
   the 24,400-byte (0x5F50) buffer with NewPtr into gAnimBufBase; the result is not checked. Every
   call then sets gAnimBufFree = 0x5F50 and gAnimBufNext = gAnimBufBase, which frees all earlier
   AllocAnimBuffer / AllocBitmap blocks at once. Called by InitSystem at start-up (so the buffer is
   allocated early) and by LoadAnimPicture before each picture is decoded. */

void InitAnimBuffer(void)

{
  if (gAnimBufAllocated == 0) {
    gAnimBufAllocated = 1;
    gAnimBufBase = NewPtr(0x5f50);
  }
  gAnimBufFree = 0x5f50;
  gAnimBufNext = gAnimBufBase;
  return;
}


// ===== AllocAnimBuffer @ 00023f68

/* Takes size bytes from the picture buffer (no overflow check).
   [source: picture.c]
   ---- analysis note:
   Bump allocator in the picture buffer: returns gAnimBufNext and advances it by size; gAnimBufFree
   -= size. There is no overflow check and gAnimBufFree is never read, so blocks past the 24,400
   bytes run into whatever follows. Nothing is freed individually - InitAnimBuffer resets the whole
   buffer. Only caller: AllocBitmap. */

Ptr AllocAnimBuffer(Size size)

{
  Ptr block;
  
  block = gAnimBufNext;
  gAnimBufNext = gAnimBufNext + size;
  gAnimBufFree = gAnimBufFree - size;
  return block;
}


// ===== AllocBitmap @ 00023f96

/* A width x height 4-plane bitmap in the picture buffer.
   [source: picture.c]
   ---- analysis note:
   Allocates a width x height 4-plane bitmap in the picture buffer: AllocAnimBuffer(14 + height *
   rowBytes), rowBytes = ((width + 15) & ~15) / 2, then fills the 14-byte BitMap header (baseAddr =
   header + 14, bounds 0,0,width,height) and returns it. The NULL check can only trigger on the
   first block when InitAnimBuffer's NewPtr failed. The size is cut to a signed word (muls.w +
   ext.l, 0x23FB0), so a bitmap over 32,767 bytes gets a negative size.
   Only caller: DecodePackBitsPlanarBitmap (scene backgrounds and animation frames). */

BitMap * AllocBitmap(short width,short height)

{
  BitMap *bitmap;
  int rowBytes;
  
  rowBytes = (int)(width + 0xfU & 0xfff0) >> 1;
  bitmap = (BitMap *)AllocAnimBuffer((long)(height * rowBytes) + 0xe);
  if (bitmap != (BitMap *)0x0) {
    bitmap->rowBytes = rowBytes;
    (bitmap->bounds).left = 0;
    (bitmap->bounds).top = 0;
    (bitmap->bounds).bottom = height;
    (bitmap->bounds).right = width;
    bitmap->baseAddr = (Ptr)(bitmap + 1);
  }
  return bitmap;
}


// ===== DrawPicture @ 00024012

/* Scene picture anim at (x, y) with random colour variants.
   [source: picture.c]
   ---- analysis note:
   DrawPictureEx(x, y, id, 0, 0): picture with random colour variants. */

short DrawPicture(short x,short y,AnimId id)

{
  short sVar1;
  
  sVar1 = DrawPictureEx(x,y,id,0,0);
  return sVar1;
}


// ===== DrawPictureEx @ 00024034

/* Scene picture anim at (x, y) with colour variants A and B (0 = random),
   153 x 121 or 297 wide for the two-panel pictures; kept above line 200.
   [source: picture.c]
   ---- analysis note:
   Shows scene picture id at (x, y) with colour variants A/B (0 = random): frame {x, y, x + 0x99, y
   + 121}, or 0x129 wide for the two-panel pictures 100 ALLEY / 101 FORT / 103 DECK (x capped at
   31); moved up to y 77 if it would pass line 199. 0x5A (TOWN2) forces variant A 1, 0x5B is TOWN2
   with variant A 2. Calls LoadAnimPicture; returns 1. */

short DrawPictureEx(short x,short y,AnimId id,short variantA,short variantB)

{
  int twoPanels;
  Rect frame;
  short height;
  int width;
  
  twoPanels = 0;
  switch(id) {
  case ANIM_TOWN2:
    variantA = 1;
    break;
  case ANIM_TOWN2_B:
    id = ANIM_TOWN2;
    variantA = 2;
    break;
  case ANIM_ALLEY:
  case ANIM_FORT:
  case ANIM_DECK:
    twoPanels = 1;
  }
  if (twoPanels == 0) {
    width = 153;
  }
  else {
    width = 297;
    if (30 < x) {
      x = 31;
    }
  }
  height = 121;
  frame.left = x;
  frame.top = y;
  frame.right = x + width;
  frame.bottom = y + 121;
  if (199 < frame.bottom) {
    frame.top = 77;
    frame.bottom = 199;
  }
  LoadAnimPicture(id,twoPanels,variantA,variantB,&frame);
  return 1;
}


// ===== CopyBits @ 00024108

/* CopyBitsLow for a non-empty rectangle.
   [source: picture.c]
   ---- analysis note:
   Copies a width x height rectangle from src at (srcH, srcV) to dst at (dstH, dstV) via
   CopyBitsLow, unless the size is empty. No result (D0 is left over). A GrafPort * works as either
   bitmap (portBits comes first). */

void CopyBits(BitMap *src,short srcH,short srcV,BitMap *dst,short dstH,short dstV,short width,
             short height)

{
  if ((width != 0) && (height != 0)) {
    CopyBitsLow(src,srcH,srcV,dst,dstH,dstV,width,height);
  }
  return;
}


// ===== StopAnimsInRect @ 00024146

/* Stops the animation groups that overlap *r (a window drawn over them).
   [source: picture.c]
   ---- analysis note:
   Stops every running scene animation whose box overlaps r, so a window drawn over it is not
   painted over (clears flag +8 of the 0x13C-byte records at 0x3B08A). */

void StopAnimsInRect(Rect *r)

{
  int iVar1;
  AnimGroup *pAVar2;
  Rect overlap;
  
  pAVar2 = gAnimGroups;
  for (iVar1 = 0; iVar1 < gAnimGroupCount; iVar1 = iVar1 + 1) {
    if (pAVar2->running == 1) {
      overlap.left = gScenePosH + pAVar2->x;
      overlap.right = pAVar2->width + overlap.left;
      overlap.top = gScenePosV + pAVar2->y;
      overlap.bottom = pAVar2->height + overlap.top;
      if (overlap.left < r->left) {
        overlap.left = r->left;
      }
      if (r->right < overlap.right) {
        overlap.right = r->right;
      }
      if (overlap.top < r->top) {
        overlap.top = r->top;
      }
      if (r->bottom < overlap.bottom) {
        overlap.bottom = r->bottom;
      }
      if ((overlap.left < overlap.right) && (overlap.top < overlap.bottom)) {
        pAVar2->running = 0;
      }
    }
    pAVar2 = pAVar2 + 1;
  }
  return;
}


// ===== LoadPalC @ 00024206

/* Sets the colours of 'PalC' resource id: variant A of the first table,
   variant B of the second (0 = random). Remembers the variants used.
   [source: picture.c]
   ---- analysis note:
   Applies the colour variants of picture id: GetResource('PalC', id) holds two PalCGroups back to
   back; ApplyPalCVariant(groupA, variantA) and (groupB, variantB); the variants used go to
   gLastVariantA/B. No PalC resource: nothing changes. */

void LoadPalC(AnimId id,short variantA,short variantB)

{
  PalCGroup *group;
  int iVar1;
  PalCResource **res;
  short sVar2;
  
  res = (PalCResource **)GetResource(RT_PALC,id);
  if (res != (PalCResource **)0x0) {
    if (*res == (PalCResource *)0x0) {
      LoadResource((Handle)res);
    }
    HLock((Handle)res);
    group = &(*res)->groupA;
    iVar1 = group->count;
    sVar2 = ApplyPalCVariant(group,variantA);
    gLastVariantA = (byte)sVar2;
                    /* group B = group A + (count * 6 + 1) words, right after group A's entries */
    sVar2 = ApplyPalCVariant((PalCGroup *)(group->entries[0].colours + (long)(iVar1 * 6 + 1) + -2),
                             variantB);
    gLastVariantB = (byte)sVar2;
    HUnlock((Handle)res);
  }
  return;
}


// ===== ApplyPalCVariant @ 00024298

/* A colour table: count, then per entry the colour register and five
   variants. Sets variant (1-5, 0 = random) and returns it.
   [source: picture.c]
   ---- analysis note:
   Variant 0 picks a random 1..5; then sets every entry's palette colour with XBIOS 7
   Setcolor(entry.index, entry.colours[variant - 1]). Returns the variant used. */

short ApplyPalCVariant(PalCGroup *group,short variant)

{
  ulong uVar1;
  int iVar2;
  PalCEntry *pPVar3;
  
  if (variant == 0) {
    uVar1 = XbiosRandom();
    variant = (int)((uVar1 & 0xffff) % 5) + 1;
  }
  pPVar3 = group->entries;
  iVar2 = group->count;
  while (iVar2 != 0) {
                    /* XBIOS 7 Setcolor(entry->index, entry->colours[variant - 1]); entry += 12
                       bytes */
    Setcolor(pPVar3->index,pPVar3->colours[(long)variant + -1]);
    pPVar3 = pPVar3 + 1;
    iVar2 = iVar2 + -1;
  }
  return variant & 0xff;
}


// ===== GetLastPictureVariants @ 000242f8

/* The colour variants of the last picture.
   [source: picture.c]
   ---- analysis note:
   Returns gLastVariantA/B, the variants of the last picture (callers keep them per town and pass
   them back to DrawPictureEx). */

void GetLastPictureVariants(uchar *variantA,uchar *variantB)

{
  *variantA = gLastVariantA;
  *variantB = gLastVariantB;
  return;
}


// ===== UnpackBitsRow @ 0002431c

/* Unpacks one PackBits row of count bytes from *srcp (srcAvail bytes
   left) to *dstp and advances both. Returns 1 when the data runs out.
   [source: picture.c]
   ---- analysis note:
   PackBits row decoder (the Mac's UnpackBits plus a source bound): header n 0..127 copies n + 1
   literal bytes, -1..-127 repeats the next byte 1 - n times, -128 is skipped. Writes exactly dstLen
   bytes and advances *src / *dst. Returns 0 when the row is complete, 1 if srcAvail runs out or a
   run would pass dstLen (checked before copying, so it never overruns). Only caller:
   DecodePackBitsPlanarBitmap (one call per plane row). */

short UnpackBitsRow(uchar **src,uchar **dst,short srcAvail,short dstLen)

{
  bool bVar1;
  int iVar2;
  int iVar3;
  int count;
  int iVar4;
  int iVar5;
  uchar *puVar6;
  uchar *puVar7;
  uchar *in;
  char failed;
  uchar fill;
  uchar *out;
  
  out = *dst;
  failed = '\x01';
  in = *src;
  while (iVar4 = srcAvail, puVar6 = in, in = puVar6, 0 < dstLen) {
    iVar2 = iVar4 + -1;
    if (iVar4 < 1) goto LAB_00024390;
    in = puVar6 + 1;
    count = (int)(char)*puVar6;
    if (count < 0) {
      srcAvail = iVar2;
      if (count != -0x80) {
        count = 1 - count;
        if ((iVar2 < 1) || (iVar2 = dstLen - count, dstLen < count)) goto LAB_00024390;
        fill = *in;
        puVar7 = out;
        do {
          out = puVar7 + 1;
          *puVar7 = fill;
          iVar5 = count + -1;
          bVar1 = 0 < count;
          puVar7 = out;
          in = puVar6 + 2;
          srcAvail = iVar4 + -2;
          dstLen = iVar2;
          count = iVar5;
        } while (iVar5 != 0 && bVar1);
      }
    }
    else {
      count = count + 1;
      if ((iVar2 < count) ||
         (iVar4 = dstLen - count, puVar6 = out, puVar7 = in, iVar5 = count, dstLen < count))
      goto LAB_00024390;
      do {
        out = puVar6 + 1;
        *puVar6 = *puVar7;
        iVar3 = iVar5 + -1;
        bVar1 = 0 < iVar5;
        puVar6 = out;
        in = puVar7 + 1;
        puVar7 = puVar7 + 1;
        srcAvail = iVar2 - count;
        dstLen = iVar4;
        iVar5 = iVar3;
      } while (iVar3 != 0 && bVar1);
    }
  }
  failed = '\0';
LAB_00024390:
  *src = in;
  *dst = out;
  return (int)failed;
}


// ===== SaveGameDialog @ 000243aa

/* The save dialog: asks for a file name, then writes the game.  Returns 1
   when the game was saved, 0 when the player cancelled or gave up.
   [source: savegame.c]
   ---- analysis note:
   Named: SaveFileSelector, creat, WriteSaveHeader (description CStr 0x5a) + WriteSaveGame,
   FileErrorAlert retry */

short SaveGameDialog(void)

{
  int file;
  short sVar1;
  SaveReply reply;
  short fd;
  short created;
  int retry;
  SaveError err;
  Point pt;
  Handle description;
  bool isCreated;
  
  isCreated = false;
  pt.v = 50;
  pt.h = 50;
  GlobalToLocal(&pt);
  BuildSaveDescription(&description);
  file = strlen(gSaveFileName);
  if (file == 0) {
    strcpy(gSaveFileName,"SaveGame.PIR");
  }
  do {
    retry = 0;
    ClearScreen();
    SaveFileSelector("Enter a name for the saved game",gSaveFileName,&reply);
    ClearScreen();
    if (reply.good == 0) {
      DisposeHandle(description);
      goto LAB_00024436;
    }
    ShowCenteredMessage("Saving game...");
    SetCursor(gCursors + 4);
    strcpy(gSaveFileName,reply.name);
    file = creat(reply.name,1);
    if (file < 0) {
      err = ERR_CREATE;
    }
    else {
      isCreated = true;
      err = ERR_NONE;
    }
    if (err == ERR_NONE) {
      err = WriteSaveHeader(file,*description);
    }
    if (err == ERR_NONE) {
      AddLogEntry(LOG_SAVED,0);
      err = WriteSaveGame(file);
      gLogCount = gLogCount + -1;
    }
    if (err == ERR_NONE) {
      close(file);
    }
    else {
      retry = FileErrorAlert(err,reply.name);
      if (isCreated) {
        close(file);
        unlink(reply.name);
      }
    }
  } while (retry != 0);
  SetCursor(gCursors);
  DisposeHandle(description);
  if (err == ERR_NONE) {
    sVar1 = 1;
  }
  else {
LAB_00024436:
    sVar1 = 0;
  }
  return sVar1;
}


// ===== WriteSaveHeader @ 0002454e

/* Writes the header of a saved game; 0, or ERR_WRITE.
   [source: savegame.c]
   ---- analysis note:
   Writes 'mPir', the word length (incl. NUL) and the description; 0, or -4 on a write error. */

SaveError WriteSaveHeader(short fd,char *description)

{
  int iVar1;
  short descLen;
  char tag [4];
  
  builtin_strncpy(tag,"mPir",4);
  iVar1 = write(fd,tag,4);
  if (iVar1 == 4) {
    iVar1 = strlen(description);
    descLen = iVar1 + 1;
    iVar1 = write(fd,(char *)&descLen,2);
    if ((iVar1 == 2) && (iVar1 = write(fd,description,descLen), iVar1 == descLen)) {
      return ERR_NONE;
    }
  }
  return ERR_WRITE;
}


// ===== WriteSaveGame @ 000245c4

/* Writes the game state; 0, or ERR_WRITE.
   [source: savegame.c]
   ---- analysis note:
   Blocks: gPlayerState 0x104, gParty 0x1C, gOtherParties 0x54, gHiddenSites 0x18,
   0x3D5A4 8, 0x3D758 0x18, 0x3AFA6 0x20, 0x3A484 8, count.w + 4*count at 0x3D654,
   gCityHeader 0x4BA, 0x3D5B2 0xA0, 0x3AFDE 0xA8. Preceded by a header (0x2454E). */

SaveError WriteSaveGame(short fd)

{
  int iVar1;
  int iVar2;
  
  iVar1 = write(fd,&gPlayerState,0x104);
  if (((((iVar1 == 0x104) && (iVar1 = write(fd,(char *)&gParty,0x1c), iVar1 == 0x1c)) &&
       (iVar1 = write(fd,(char *)gOtherParties,0x54), iVar1 == 0x54)) &&
      ((((iVar1 = write(fd,(char *)gHiddenSites,0x18), iVar1 == 0x18 &&
         (iVar1 = write(fd,(char *)&gMission,8), iVar1 == 8)) &&
        ((iVar1 = write(fd,&gSaveBlock3D758,0x18), iVar1 == 0x18 &&
         ((iVar1 = write(fd,(char *)gVillains,0x20), iVar1 == 0x20 &&
          (iVar1 = write(fd,(char *)gPrisoners,8), iVar1 == 8)))))) &&
       (iVar1 = gLogCount * 4 + 2, iVar2 = write(fd,(char *)&gLogCount,iVar1), iVar2 == iVar1)))) &&
     (((iVar1 = write(fd,(char *)&gCityData,0x4ba), iVar1 == 0x4ba &&
       (iVar1 = write(fd,(char *)&gVoyageState,0xa0), iVar1 == 0xa0)) &&
      (iVar1 = write(fd,(char *)gPortraitVariants,0xa8), iVar1 == 0xa8)))) {
    return ERR_NONE;
  }
  return ERR_WRITE;
}


// ===== LoadGameDialog @ 00024784

/* The load dialog: lets the player pick a saved game and reads it.
   Returns 1 when a game was loaded.
   [source: savegame.c]
   ---- analysis note:
   Named: LoadFileSelector, open, ReadSaveHeader + ReadSaveGame, FileErrorAlert retry */

short LoadGameDialog(void)

{
  int file;
  short sVar1;
  SaveReply reply;
  SaveError err;
  short retry;
  short fd;
  Point pt;
  
  pt.v = 10;
  pt.h = 10;
  GlobalToLocal(&pt);
  do {
    retry = 0;
    ClearScreen();
    LoadFileSelector("Select a saved game and click \'Load\'",&reply);
    ClearScreen();
    if (reply.good == 0) goto LAB_00024870;
    ShowCenteredMessage("Loading game...");
    SetCursor(gCursors + 4);
    strcpy(gSaveFileName,reply.name);
    file = open(reply.name,OPEN_READ);
    if (file < 0) {
      err = ERR_OPEN;
    }
    else {
      err = ReadSaveHeader(file);
      if (err == ERR_NONE) {
        err = ReadSaveGame(file);
      }
      close(file);
    }
    if (err != ERR_NONE) {
      retry = FileErrorAlert(err,reply.name);
    }
  } while (retry != 0);
  if (err == ERR_NONE) {
    sVar1 = 1;
  }
  else {
LAB_00024870:
    sVar1 = 0;
  }
  return sVar1;
}


// ===== ReadSaveHeader @ 00024876

/* Reads past the header of a saved game; 0, or ERR_READ.  Neither the tag
   nor the length is checked.
   [source: savegame.c]
   ---- analysis note:
   Reads and skips the tag, length and description; 0, or -2 on a read error.
   The length is not checked against the 256-byte desc (a longer one overwrites tag, descLen and the
   frame), and the tag is not compared with 'mPir'. */

SaveError ReadSaveHeader(short fd)

{
  int iVar1;
  char desc [256];
  char tag [4];
  short descLen;
  
  iVar1 = read(fd,tag,4);
  if (((iVar1 == 4) && (iVar1 = read(fd,(char *)&descLen,2), iVar1 == 2)) &&
     (iVar1 = read(fd,desc,descLen), iVar1 == descLen)) {
    return ERR_NONE;
  }
  return ERR_READ;
}


// ===== ReadSaveGame @ 000248d2

/* Reads the game state; 0, or ERR_READ.
   [source: savegame.c]
   ---- analysis note:
   Mirror of WriteSaveGame. */

SaveError ReadSaveGame(short fd)

{
  int iVar1;
  int iVar2;
  
  iVar1 = read(fd,&gPlayerState,0x104);
  if (((((iVar1 == 0x104) && (iVar1 = read(fd,(char *)&gParty,0x1c), iVar1 == 0x1c)) &&
       (iVar1 = read(fd,(char *)gOtherParties,0x54), iVar1 == 0x54)) &&
      (((iVar1 = read(fd,(char *)gHiddenSites,0x18), iVar1 == 0x18 &&
        (iVar1 = read(fd,(char *)&gMission,8), iVar1 == 8)) &&
       ((iVar1 = read(fd,&gSaveBlock3D758,0x18), iVar1 == 0x18 &&
        ((iVar1 = read(fd,(char *)gVillains,0x20), iVar1 == 0x20 &&
         (iVar1 = read(fd,(char *)gPrisoners,8), iVar1 == 8)))))))) &&
     ((iVar1 = read(fd,(char *)&gLogCount,2), iVar1 == 2 &&
      ((((iVar1 = gLogCount << 2, iVar2 = read(fd,(char *)gLog,iVar1), iVar2 == iVar1 &&
         (iVar1 = read(fd,(char *)&gCityData,0x4ba), iVar1 == 0x4ba)) &&
        (iVar1 = read(fd,(char *)&gVoyageState,0xa0), iVar1 == 0xa0)) &&
       (iVar1 = read(fd,(char *)gPortraitVariants,0xa8), iVar1 == 0xa8)))))) {
    return ERR_NONE;
  }
  return ERR_READ;
}


// ===== BuildSaveDescription @ 00024ab4

/* *out = the description of the game for the file selector:
   "<name> in <town> (<year>) / <Difficulty>; <gold>0 gold pieces."
   [source: savegame.c]
   ---- analysis note:
   *out = CStr 0x5A '%s in %s (%u) / %s; %u0 gold pieces.' with gPlayerName, the town, the year,
   the capitalised CSt#7 difficulty word and gPersonalGold10. */

void BuildSaveDescription(Handle *out)

{
  Handle ppcVar1;
  char *pcVar2;
  char *pcVar3;
  char *pcVar4;
  undefined2 uVar5;
  char difficulty [32];
  Handle desc;
  int year;
  
  FormatIndString(difficulty,CSTL_DIFFICULTY,(uint)gDifficulty);
  if (('`' < difficulty[0]) && (difficulty[0] < '{')) {
    difficulty[0] = difficulty[0] + -0x20;
  }
  pcVar4 = difficulty;
  year = (uint)gEra * 0x14 + gYearsInEra + 0x618;
  pcVar3 = gCurrentCity->name;
  pcVar2 = gPlayerName;
  uVar5 = gPersonalGold10;
  ppcVar1 = GetCStr(CSTR_SAVE_DESCRIPTION);
  ppcVar1 = FormatHandle(ppcVar1,pcVar2,pcVar3,year,(int)((ulong)pcVar4 >> 0x10),(int)pcVar4,uVar5);
  *out = ppcVar1;
  return;
}


// ===== FileErrorAlert @ 00024b44

/* The "can't ... game file" alert: 1 for "Try again", 0 for "Cancel".
   [source: savegame.c]
   ---- analysis note:
   Named: "Can't write/create/read/open game file" alert with Try again / Cancel */

short FileErrorAlert(SaveError err,char *fileName)

{
  AlertButton button;
  char *s2;
  char str [256];
  
  ClearScreen();
  switch(err) {
  case ERR_WRITE:
    s2 = "$4Can\'t write game file ";
    break;
  case ERR_CREATE:
    s2 = "$4Can\'t create game file ";
    break;
  case ERR_READ:
    s2 = "$4Can\'t read game file ";
    break;
  case ERR_OPEN:
    s2 = "$4Can\'t open game file ";
    break;
  default:
    s2 = "$4Disk Error";
  }
  strcpy(str,s2);
  strcat(str,fileName);
  button = AlertBox(30,90,str,"Try again","Cancel");
  return (short)(button == ALERT_LEFT);
}


// ===== HallOfFame @ 00024bdc

/* Shows the Hall of Fame, entering the player with title and score unless
   title is HOF_SHOW_ONLY.
   [source: savegame.c]
   ---- analysis note:
   ReadHallOfFame, WriteHallOfFame(fd, title, score), close. title -99: only show the table. */

void HallOfFame(short title,short score)

{
  gHallOfFameFile = ReadHallOfFame();
  if (0 < gHallOfFameFile) {
    WriteHallOfFame(gHallOfFameFile,title,score);
    close(gHallOfFameFile);
    gHallOfFameFile = -1;
  }
  return;
}


// ===== ReadHallOfFame @ 00024c1e

/* Opens the Hall of Fame file for reading and writing, creating it if need be.
   [source: savegame.c]
   ---- analysis note:
   EnsureResFileOpen, then open HALL_O_F.AME for read/write, or create it; returns the handle. */

short ReadHallOfFame(void)

{
  short fd;
  
  EnsureResFileOpen();
  fd = open("HALL_O_F.AME",OPEN_RDWR);
  if (fd == -1) {
    fd = creat("HALL_O_F.AME",2);
  }
  return fd;
}


// ===== WriteHallOfFame @ 00024c64

/* Reads the table (empty if the file is short), enters the player before the
   first lower score, shows the table with the new entry in HOF_NEW_COLOR, waits
   for a click and writes the table back if it changed.
   [source: savegame.c]
   ---- analysis note:
   Reads the 10 entries (zeroed if the file is short), inserts the player before the first lower
   score unless title == -99, draws 'Pirates! Hall of Fame' (name, CSt#262[title], score; the new
   entry in colour 4),
   waits for a click and writes the table back when it changed. */

short WriteHallOfFame(short fd,short title,short score)

{
  int iVar1;
  short sVar2;
  long newPos;
  long i;
  HallOfFameEntry *p;
  HallOfFameEntry *src;
  short v;
  short changed;
  short rowY;
  Rect box;
  char jobName [256];
  HallOfFameEntry table [10];
  short seekPos;
  short tableSize;
  bool inserted;
  
  newPos = -1;
  rowY = 0x2c;
  inserted = false;
  iVar1 = read(fd,table[0].name,0xa0);
  if (iVar1 != 0xa0) {
    p = table;
    for (i = 0; i < 0x28; i = i + 1) {
      p->name[0] = '\0';
      p->name[1] = '\0';
      p->name[2] = '\0';
      p->name[3] = '\0';
      p = (HallOfFameEntry *)(p->name + 4);
    }
  }
  if (title != -99) {
    newPos = 0;
    for (p = table; ((newPos < 10 && (score <= p->score)) && (p->name[0] != '\0')); p = p + 1) {
      newPos = newPos + 1;
    }
    if (newPos < 10) {
      inserted = true;
      p = table + 9;
      src = table + 8;
      for (i = 8; newPos <= i; i = i + -1) {
        sVar2 = src->score;
        p->title = src->title;
        p->score = sVar2;
        *(undefined4 *)(p->name + 8) = *(undefined4 *)(src->name + 8);
        *(undefined4 *)(p->name + 4) = *(undefined4 *)(src->name + 4);
        *(undefined4 *)p->name = *(undefined4 *)src->name;
        p = p + -1;
        src = src + -1;
      }
      strcpy(p->name,gPlayerName);
      p->title = title;
      p->score = score;
    }
  }
  ClearScreen();
  box.left = 6;
  box.right = 313;
  box.top = 16;
  box.bottom = 128;
  FillRectColor(&box,gThePort->bkColor);
  DrawWindowFrame(&box,2);
  gThePort->fgColor = COLOR_BLUE;
  v = 32;
  iVar1 = strlen("Pirates! Hall of Fame");
  sVar2 = TextWidth("Pirates! Hall of Fame",0,iVar1);
  MoveTo(160 - sVar2 / 2,v);
  DrawCString("Pirates! Hall of Fame");
  gThePort->fgColor = COLOR_TEXT;
  for (i = 0; (i < 10 && (table[i].name[0] != '\0')); i = i + 1) {
    if (i == newPos) {
      gThePort->fgColor = COLOR_HILITE;
    }
    MoveTo(24,rowY);
    DrawCString(table[i].name);
    MoveTo(138,rowY);
    FormatIndString(jobName,CSTL_RETIRE_JOBS,table[i].title);
    DrawCString(jobName);
    MoveTo(264,rowY);
    DrawNumberPadded(table[i].score,3);
    gThePort->fgColor = COLOR_TEXT;
    rowY = rowY + 8;
  }
  sVar2 = WaitClickToContinue(120,160);
  if ((title != -99) && (sVar2 = 0, inserted)) {
    lseek(fd,0,SEEK_START);
    sVar2 = write(fd,table[0].name,0xa0);
  }
  return sVar2;
}


// ===== DrawLoadDialog @ 00024ef6

/* The load selector's frame, title, current directory, file list box
   (listRect) and description box (infoRect).
   [source: filesel.c]
   ---- analysis note:
   Load selector: frame, title, current directory, saved-games list box and 'Game Information' box.
    */

void DrawLoadDialog(char *title,Rect *dialogRect,Rect *listRect,Rect *infoRect)

{
  int h;
  char dirPath [100];
  int left;
  
  dialogRect->left = 15;
  dialogRect->top = 2;
  dialogRect->right = 304;
  dialogRect->bottom = 197;
  gThePort->fgColor = COLOR_TEXT;
  FillRectColor(dialogRect,gThePort->bkColor);
  DrawWindowFrame(dialogRect,9);
  InsetRect(dialogRect,6,6);
  left = dialogRect->left;
  h = left + 4;
  MoveTo(h,14);
  gThePort->fgColor = COLOR_BLUE;
  DrawCString(title);
  gThePort->fgColor = COLOR_TEXT;
  MoveTo(h,23);
  DrawCString("The current directory is");
  MoveTo(h,31);
  GetCurrentDirPath(dirPath);
  DrawCString(dirPath);
  MoveTo(h,40);
  DrawCString("Saved games in this directory");
  listRect->left = h;
  listRect->top = 43;
  listRect->right = left + 124;
  listRect->bottom = 141;
  FrameRect(listRect);
  MoveTo(h,152);
  DrawCString("Game Information");
  infoRect->left = h;
  infoRect->top = 154;
  infoRect->right = dialogRect->right + -4;
  infoRect->bottom = 172;
  FrameRect(infoRect);
  return;
}


// ===== DrawSaveDialog @ 00025090

/* The save selector's frame, title, current directory, file list box
   (listRect) and name field (fieldRect, followed by ".PIR").
   [source: filesel.c]
   ---- analysis note:
   Named: frame, title, path, file list and name field of the save selector */

void DrawSaveDialog(char *title,Rect *dialogRect,Rect *listRect,Rect *fieldRect)

{
  int h;
  char dirPath [100];
  int left;
  
  dialogRect->left = 48;
  dialogRect->top = 2;
  dialogRect->right = 284;
  dialogRect->bottom = 193;
  gThePort->fgColor = COLOR_TEXT;
  FillRectColor(dialogRect,gThePort->bkColor);
  DrawWindowFrame(dialogRect,9);
  InsetRect(dialogRect,6,6);
  left = dialogRect->left;
  h = left + 4;
  MoveTo(h,14);
  gThePort->fgColor = COLOR_BLUE;
  DrawCString(title);
  gThePort->fgColor = COLOR_TEXT;
  MoveTo(h,23);
  DrawCString("The current directory is");
  MoveTo(h,31);
  GetCurrentDirPath(dirPath);
  DrawCString(dirPath);
  MoveTo(h,40);
  DrawCString("Saved games in this directory");
  listRect->left = h;
  listRect->top = 43;
  listRect->right = left + 124;
  listRect->bottom = 141;
  FrameRect(listRect);
  MoveTo(h,152);
  DrawCString("Save File Name :");
  fieldRect->left = h;
  fieldRect->top = 154;
  fieldRect->right = left + 124;
  fieldRect->bottom = 168;
  FrameRect(fieldRect);
  fieldRect->right = fieldRect->right + -32;
  MoveTo(fieldRect->right,fieldRect->bottom + -3);
  gThePort->fgColor = COLOR_DIM;
  DrawCString(".PIR");
  gThePort->fgColor = COLOR_TEXT;
  return;
}


// ===== SetupFileDialogButtons @ 00025272

/* Page Up and Page Down right of the list, Cancel and Load (DIALOG_LOAD)
   or Save at the bottom; makes them the button list with ids BTN_....
   [source: filesel.c]
   ---- analysis note:
   Titles Page Up / Page Down / Cancel / Load (mode 3) or Save, places them right of the
   list and above the dialog bottom, SetButtonList(buttons, 4), ids 0..3. */

void SetupFileDialogButtons(Button *buttons,Rect *dialogRect,Rect *listRect,FileDialogMode mode)

{
  undefined2 uVar1;
  short id;
  int coord;
  
  strcpy(buttons->title,"Page Up");
  strcpy(buttons[1].title,"Page Down");
  strcpy(buttons[2].title,"Cancel");
  if (mode == DIALOG_LOAD) {
    uVar1 = 0x7a41;
  }
  else {
    uVar1 = 0x7a46;
  }
  strcpy(buttons[3].title,(char *)CONCAT22(3,uVar1));
  coord = listRect->right + 6;
  buttons[3].rect.left = coord;
  buttons[1].rect.left = coord;
  (buttons->rect).left = coord;
  coord = listRect->right + 0x54;
  buttons[3].rect.right = coord;
  buttons[1].rect.right = coord;
  (buttons->rect).right = coord;
  buttons[2].rect.right = buttons[3].rect.left + -6;
  buttons[2].rect.left = buttons[2].rect.right + -78;
  coord = dialogRect->bottom + -1;
  buttons[3].rect.bottom = coord;
  buttons[2].rect.bottom = coord;
  coord = buttons[2].rect.bottom + -0x10;
  buttons[3].rect.top = coord;
  buttons[2].rect.top = coord;
  buttons[1].rect.bottom = listRect->bottom;
  buttons[1].rect.top = listRect->bottom + -16;
  (buttons->rect).top = listRect->top;
  (buttons->rect).bottom = listRect->top + 16;
  SetButtonList(buttons,4);
  for (id = 0; id < 4; id = id + 1) {
    buttons->id = id;
    buttons = buttons + 1;
  }
  return;
}


// ===== DrawFileList @ 0002539c

/* Clears the list box and draws up to twelve names from first on.
   [source: filesel.c]
   ---- analysis note:
   Clears listRect (inset 1) and draws up to 12 file names from first, 8 pixels apart. */

void DrawFileList(Rect *listRect,SaveFileEntry *first)

{
  int h;
  int rows;
  int v;
  Rect box;
  
  box.right = listRect->right;
  box.bottom = listRect->bottom;
  box.left = listRect->left;
  box.top = listRect->top;
  InsetRect(&box,1,1);
  FillRectColor(&box,gThePort->bkColor);
  h = box.left + 3;
  v = box.top + 7;
  rows = 0xc;
  for (; (rows != 0 && (first != (SaveFileEntry *)0x0)); first = first->next) {
    MoveTo(h,v);
    DrawCString(first->name);
    v = v + 8;
    rows = rows + -1;
  }
  return;
}


// ===== DrawFileDescription @ 0002542a

/* Clears the description box and draws the description of entry.
   [source: filesel.c]
   ---- analysis note:
   Clears infoRect and draws entry->line1 / line2 in colour 4 (nothing more if entry is NULL). */

void DrawFileDescription(Rect *infoRect,SaveFileEntry *entry)

{
  int h;
  Rect box;
  ColorIndex savedFg;
  short top;
  
  box.right = infoRect->right;
  box.bottom = infoRect->bottom;
  box.left = infoRect->left;
  box.top = infoRect->top;
  InsetRect(&box,1,1);
  FillRectColor(&box,gThePort->bkColor);
  h = box.left + 3;
  top = box.top;
  if (entry != (SaveFileEntry *)0x0) {
    savedFg = gThePort->fgColor;
    gThePort->fgColor = COLOR_HILITE;
    MoveTo(h,box.top + 7);
    DrawCString(entry->line1);
    MoveTo(h,top + 15);
    DrawCString(entry->line2);
    gThePort->fgColor = savedFg;
  }
  return;
}


// ===== HiliteFileListItem @ 000254e6

/* Shows item highlighted (on) or not, when it is on the page starting at top.
   [source: filesel.c]
   ---- analysis note:
   Row item->number - top->number (0..11) of the list recoloured 9 -> 4 (on) or 4 -> 9. */

void HiliteFileListItem(Rect *listRect,SaveFileEntry *item,SaveFileEntry *top,short on)

{
  short to;
  short from;
  Rect rowRect;
  int row;
  
  if (((top != (SaveFileEntry *)0x0) &&
      (row = item->number - top->number, top->number <= item->number)) && (row < 0xc)) {
    row = listRect->top + row * 8;
    rowRect.top = row + 2;
    rowRect.bottom = row + 8;
    rowRect.left = listRect->left + 1;
    rowRect.right = listRect->right + -1;
    HideCursor();
    if (on == 0) {
      to = 9;
      from = 4;
    }
    else {
      to = 4;
      from = 9;
    }
    RecolorRect(&rowRect,from,to);
    ShowCursor();
  }
  return;
}


// ===== FileListClick @ 0002557e

/* A click in the list at where selects the file under it.
   [source: filesel.c]
   ---- analysis note:
   Row (where.v - listRect.top - 2) / 8 (0..11) -> entry top->number + row (<= count) becomes
   *selected:
   hilite moved, description redrawn in infoRect. */

void FileListClick(Point where,Rect *listRect,SaveFileEntry **selected,SaveFileEntry *top,
                  short count,Rect *infoRect)

{
  int iVar1;
  int iVar2;
  SaveFileEntry *item;
  
  if (top != (SaveFileEntry *)0x0) {
    iVar2 = where.v - (listRect->top + 2) >> 3;
    if (iVar2 < 1) {
      iVar2 = 0;
    }
    if (10 < iVar2) {
      iVar2 = 0xb;
    }
    iVar1 = iVar2 + top->number;
    if ((iVar1 != (*selected)->number) && (iVar1 <= count)) {
      HiliteFileListItem(listRect,*selected,top,0);
      item = top;
      for (; iVar2 != 0; iVar2 = iVar2 + -1) {
        item = item->next;
      }
      HiliteFileListItem(listRect,item,top,1);
      DrawFileDescription(infoRect,item);
      *selected = item;
    }
  }
  return;
}


// ===== FileListPage @ 00025644

/* Pages the list up (dir 0) or down by eleven names, dims Page Up and Page
   Down at the ends, and redraws it; *top becomes the new first line.
   [source: filesel.c]
   ---- analysis note:
   dir 0 up / 1 down by 11 lines (top number clamped to 1 .. count - 11), dims Page Up / Page Down
   at the ends, redraws the list from the new top, re-hilites selected, *top = the new top node. */

void FileListPage(short dir,Rect *listRect,Button *buttons,SaveFileEntry **top,
                 SaveFileEntry *selected,short count,SaveFileEntry *first)

{
  int iVar1;
  int iVar2;
  ButtonFlags BVar3;
  
  iVar2 = count + -0xb;
  if (dir == 0) {
    iVar1 = (*top)->number + -0xb;
  }
  else {
    iVar1 = (*top)->number + 0xb;
  }
  if (iVar1 < iVar2) {
    if (iVar1 < 2) {
      BVar3 = BTN_DIMMED;
      iVar2 = 1;
    }
    else {
      BVar3 = 0;
      iVar2 = iVar1;
    }
    SetButtonHilite(buttons,BVar3);
    BVar3 = 0;
  }
  else {
    SetButtonHilite(buttons,0);
    BVar3 = BTN_DIMMED;
  }
  SetButtonHilite(buttons + 1,BVar3);
  for (; first->number != iVar2; first = first->next) {
  }
  DrawFileList(listRect,first);
  if (selected != (SaveFileEntry *)0x0) {
    HiliteFileListItem(listRect,selected,first,1);
  }
  *top = first;
  return;
}


// ===== ReadSaveFileInfo @ 00025710

/* A new list entry for the file of dta when it is a saved game ('mPir'),
   with its description when withInfo is set; NULL otherwise.  The lengths
   are not checked.
   [source: filesel.c]
   ---- analysis note:
   Opens dta->d_fname; needs tag 'mPir'. New 0x74-byte node with the name and,
   if withInfo, the description (word length + text: line1 up to CR, line2 the rest; no bounds). The
   length word is read into the 120-byte desc unchecked (MWC read sign-extends it); with no CR or
   length 0 the line-1 counter ends at -1 (decrement before the test, 0x25820), the CR skip makes it
   -2, and the line-2 loop copies 65,534 bytes. NULL if not a save. */

SaveFileEntry * ReadSaveFileInfo(DTA *dta,short withInfo)

{
  int iVar1;
  SaveFileEntry *p;
  char *dst;
  char *src;
  bool ok;
  char desc [120];
  long tag;
  short descLen;
  int fh;
  SaveFileEntry *sfe;
  
  sfe = (SaveFileEntry *)0x0;
  fh = open(dta->d_fname,OPEN_READ);
  ok = false;
  if (-1 < fh) {
    iVar1 = read(fh,(char *)&tag,4);
    if ((iVar1 == 4) && (tag == L'\x6d506972')) {
      ok = true;
    }
    else {
      ok = false;
    }
  }
  if (ok) {
    sfe = (SaveFileEntry *)NewPtr(0x74);
    if (sfe != (SaveFileEntry *)0x0) {
      p = sfe;
      for (iVar1 = 0; iVar1 < 0x74; iVar1 = iVar1 + 1) {
        p->name[0] = '\0';
        p = (SaveFileEntry *)(p->name + 1);
      }
      strcpy((char *)sfe,dta->d_fname);
    }
    if ((sfe != (SaveFileEntry *)0x0) && (withInfo != 0)) {
      iVar1 = read(fh,(char *)&descLen,2);
      ok = false;
      if (iVar1 == 2) {
        iVar1 = read(fh,desc,descLen);
        ok = iVar1 == descLen;
      }
      if (ok) {
        dst = sfe->line1;
        for (src = desc; (descLen != 0 && (*src != '\r')); src = src + 1) {
          *dst = *src;
          dst = dst + 1;
          descLen = descLen + -1;
        }
        *dst = '\0';
        iVar1 = 0;
        if (descLen + -1 != 0) {
          src = src + 1;
          iVar1 = descLen + -2;
        }
        dst = sfe->line2;
        for (; iVar1 != 0; iVar1 = iVar1 + -1) {
          *dst = *src;
          dst = dst + 1;
          src = src + 1;
        }
        *dst = '\0';
      }
    }
  }
  if (-1 < fh) {
    close(fh);
  }
  if (!ok) {
    if (sfe != (SaveFileEntry *)0x0) {
      DisposePtr(sfe->name);
    }
    sfe = (SaveFileEntry *)0x0;
  }
  return sfe;
}


// ===== FreeFileList @ 0002588c

/* Frees every entry of a list.
   [source: filesel.c]
   ---- analysis note:
   DisposePtr on every node. */

void FreeFileList(SaveFileEntry *first)

{
  SaveFileEntry *pSVar1;
  
  while (first != (SaveFileEntry *)0x0) {
    pSVar1 = first->next;
    DisposePtr(first->name);
    first = pSVar1;
  }
  return;
}


// ===== InsertFileSorted @ 000258bc

/* Inserts node into the list *head, sorted by name.
   [source: filesel.c]
   ---- analysis note:
   strcmp-sorted insert into the doubly linked list. */

void InsertFileSorted(SaveFileEntry **head,SaveFileEntry *node)

{
  int iVar1;
  SaveFileEntry *s2;
  
  if (*head != (SaveFileEntry *)0x0) {
    s2 = *head;
    while (iVar1 = strcmp(node->name,s2->name), 0 < iVar1) {
      if (s2->next == (SaveFileEntry *)0x0) {
        s2->next = node;
        node->prev = s2;
        return;
      }
      s2 = s2->next;
    }
    if (s2->prev != (SaveFileEntry *)0x0) {
      s2->prev->next = node;
      node->prev = s2->prev;
      s2->prev = node;
      node->next = s2;
      return;
    }
    s2->prev = node;
    node->next = s2;
  }
  *head = node;
  return;
}


// ===== ScanSaveFiles @ 00025932

/* The sorted, numbered list of the saved games here; *count = their number.
   
   Hand edit (source/tools/handedits.py): the original shares one test of d0
   between Fsfirst and Fsnext,
    trap Fsfirst; X: move.l d0,d0; bne out; <body>; trap Fsnext; bra X
   while the compiler tests again after Fsnext ("move.l d0,d0; beq body", 2
   bytes more). No C form gives the shared test, so the build compiles this
   module with cc -S, replaces the bottom test with "bra.s X" and assembles it.
   [source: filesel.c]
   ---- analysis note:
   Fsfirst/Fsnext over *.PIR: ReadSaveFileInfo + InsertFileSorted for each, numbers the nodes,
   *count = their number; returns the first node. */

SaveFileEntry * ScanSaveFiles(short *count,short withInfo)

{
  long lVar1;
  SaveFileEntry *node;
  int n;
  DTA dta;
  SaveFileEntry *head;
  
  head = (SaveFileEntry *)0x0;
  n = 0;
  Fsetdta(&dta);
  lVar1 = Fsfirst("*.PIR",0);
  while (lVar1 == 0) {
    node = ReadSaveFileInfo(&dta,withInfo);
    if (node != (SaveFileEntry *)0x0) {
      InsertFileSorted(&head,node);
    }
    lVar1 = Fsnext();
  }
  for (node = head; node != (SaveFileEntry *)0x0; node = node->next) {
    n = n + 1;
    node->number = n;
  }
  *count = n;
  return head;
}


// ===== FileExists @ 000259bc

/* 1 if the file name exists.
   [source: filesel.c]
   ---- analysis note:
   Fsetdta(local DTA) + Fsfirst(name, 0): 1 if the file exists, else 0. */

short FileExists(char *name)

{
  long lVar1;
  DTA dta;
  
  Fsetdta(&dta);
  lVar1 = Fsfirst(name,0);
  return (short)(lVar1 == 0);
}


// ===== LoadFileSelector @ 000259e8

/* The load selector: the saved games with their descriptions.  On Load,
   reply->name is the chosen file and reply->good 1; on Cancel good is 0.
   [source: filesel.c]
   ---- analysis note:
   Load dialog: list of save files with descriptions (DrawFileDescription, FileListClick), Page
   Up / Down, Cancel, Load (default when there are files). Load: reply->name = selected name, good =
   1; Cancel: 0. */

void LoadFileSelector(char *prompt,SaveReply *reply)

{
  short cursorLevel;
  long lVar1;
  short sVar2;
  long lVar3;
  short cursorHidden;
  short savedFg;
  SaveFileEntry *selected;
  SaveFileEntry *top;
  SaveFileEntry *first;
  short count;
  short choice;
  Button buttons [4];
  Rect infoRect;
  Rect listRect;
  Rect dialogRect;
  ColorIndex fgColor;
  
  choice = -1;
  fgColor = gThePort->fgColor;
  cursorLevel = GetCursorLevel();
  if (cursorLevel < 0) {
    ShowCursor();
  }
  if ((int)gDriveMode < 2) {
    PromptInsertDisk("a disk with saved games",gDriveNames[(int)gDriveMode]);
    lVar3 = (long)(int)gDriveMode;
                    /* if (Dgetdrv() != gDriveMode) Dsetdrv(gDriveMode): in floppy mode the save
                       disk is drive gDriveMode
                       (A: with one floppy drive, B: with two). GEMDOS calls are shown through the
                       stubs of ApplyGemdosBiosStubs.java. */
    lVar1 = Dgetdrv();
    if (lVar1 != lVar3) {
      Dsetdrv(gDriveMode);
    }
  }
  DrawLoadDialog(prompt,&dialogRect,&listRect,&infoRect);
  SetupFileDialogButtons(buttons,&dialogRect,&listRect,DIALOG_LOAD);
  selected = ScanSaveFiles(&count,1);
  top = selected;
  first = selected;
  DrawFileList(&listRect,selected);
  DrawFileDescription(&infoRect,selected);
  HiliteFileListItem(&listRect,selected,top,1);
  if (count == 0) {
    buttons[3].flags = BTN_DIMMED;
  }
  else {
    buttons[3].flags = BTN_DEFAULT;
  }
  buttons[2].flags = (ButtonFlags)(count == 0);
  if (count < 0xd) {
    buttons[0].flags = BTN_HIDDEN;
    buttons[1].flags = BTN_HIDDEN;
  }
  else {
    buttons[0].flags = BTN_DIMMED;
    buttons[1].flags = 0;
  }
  DrawButtonList();
  FlushEvents();
  while (choice < 2) {
    while (choice == -1) {
      sVar2 = GetNextEventHotkeys(-1,&gEvent);
      if (sVar2 != 0) {
        if (gEvent.what == MOUSE_DOWN) {
          LocalToGlobal(&gEvent.where);
          sVar2 = PtInRect(gEvent.where,&listRect);
          if (sVar2 == 0) {
            choice = FindAndTrackButton(gEvent.where);
          }
          else {
            FileListClick(gEvent.where,&listRect,&selected,top,count,&infoRect);
          }
        }
        else if ((gEvent.what == KEY_DOWN) && ((gEvent.message & 0xffU) == 0xd)) {
          if (buttons[3].flags == BTN_DEFAULT) {
            choice = 3;
          }
          else {
            choice = 2;
          }
        }
      }
    }
    switch(choice) {
    case 0:
    case 1:
      FileListPage(choice,&listRect,buttons,&top,selected,count,first);
      choice = -1;
      break;
    case 2:
      reply->good = 0;
      break;
    case 3:
      strcpy(reply->name,selected->name);
      reply->good = 1;
    }
  }
  ClearButtonList();
  FreeFileList(first);
  gThePort->fgColor = fgColor;
  if (cursorLevel < 0) {
    HideCursor();
  }
  return;
}


// ===== SaveFileSelector @ 00025cb2

/* The save selector: a name field with defaultName up to its '.' (which is
   overwritten) and the saved games of the directory.  Names are upper case,
   at most eight characters, without spaces.  On Save, reply->name is the
   name + ".PIR" and good 1, unless an existing file is not to be replaced.
   [source: filesel.c]
   ---- analysis note:
   Save dialog: prompt, a TE field with defaultName up to its '.' (the '.' is overwritten with 0),
   the save-file list (paged when > 12 files), Cancel / Save. Names: upper case, no spaces, at most
   8 characters.
   Save: reply->name = name + ".PIR", good = 1, 'Replace existing NAME?' if it exists; Cancel: good
   = 0. */

void SaveFileSelector(char *prompt,char *defaultName,SaveReply *reply)

{
  short cursorLevel;
  long lVar1;
  int n;
  short hit;
  AlertButton AVar2;
  long lVar3;
  bool hasName;
  undefined2 uVar4;
  undefined2 uVar5;
  char alertText [60];
  char *dot;
  TEHandle hTE;
  ColorIndex savedFg;
  SaveFileEntry *listPos;
  SaveFileEntry *fileList;
  uint key;
  int fileCount;
  int choice;
  Button buttons [4];
  Rect fieldRect;
  Rect listRect;
  Rect dialogRect;
  
  choice = -1;
  savedFg = gThePort->fgColor;
  cursorLevel = GetCursorLevel();
  if (cursorLevel < 0) {
    ShowCursor();
  }
  if ((int)gDriveMode < 2) {
    PromptInsertDisk("a formatted disk",gDriveNames[(int)gDriveMode]);
    lVar3 = (long)(int)gDriveMode;
                    /* if (Dgetdrv() != gDriveMode) Dsetdrv(gDriveMode): in floppy mode the save
                       disk is drive gDriveMode
                       (A: with one floppy drive, B: with two). GEMDOS calls are shown through the
                       stubs of ApplyGemdosBiosStubs.java. */
    lVar1 = Dgetdrv();
    if (lVar1 != lVar3) {
      Dsetdrv(gDriveMode);
    }
  }
  DrawSaveDialog(prompt,&dialogRect,&listRect,&fieldRect);
  SetupFileDialogButtons(buttons,&dialogRect,&listRect,DIALOG_SAVE);
  InsetRect(&fieldRect,3,3);
  hTE = TENew(&fieldRect);
  dot = strchr(defaultName,0x2e);
  if (dot != (char *)0x0) {
    *dot = '\0';
  }
  uVar4 = (undefined2)((ulong)hTE >> 0x10);
  uVar5 = SUB42(hTE,0);
  n = strlen(defaultName);
  TESetText(defaultName,(long)n,(TEHandle)CONCAT22(uVar4,uVar5));
  TESetSelect(0,0x32,hTE);
  TEUpdate(&fieldRect,hTE);
  TEActivate(hTE);
  listPos = ScanSaveFiles(&fileCount,0);
  gThePort->fgColor = COLOR_DIM;
  fileList = listPos;
  DrawFileList(&listRect,listPos);
  gThePort->fgColor = COLOR_TEXT;
  hasName = (*hTE)->teLength == 0;
  if (hasName) {
    buttons[3].flags = BTN_DIMMED;
  }
  else {
    buttons[3].flags = BTN_DEFAULT;
  }
  buttons[2].flags = (ButtonFlags)hasName;
  if (fileCount < 0xd) {
    buttons[0].flags = BTN_HIDDEN;
    buttons[1].flags = BTN_HIDDEN;
  }
  else {
    buttons[0].flags = BTN_DIMMED;
    buttons[1].flags = 0;
  }
  DrawButtonList();
  FlushEvents();
  while (choice < 2) {
    while (choice == -1) {
      TEIdle(hTE);
      hasName = (*hTE)->teLength != 0;
      if (hasName) {
        SetButtonHilite(buttons + 3,BTN_DEFAULT);
      }
      else {
        SetButtonHilite(buttons + 3,BTN_DIMMED);
      }
      SetButtonHilite(buttons + 2,(uint)!hasName);
      hit = GetNextEventHotkeys(-1,&gEvent);
      if (hit != 0) {
        if (gEvent.what == MOUSE_DOWN) {
          LocalToGlobal(&gEvent.where);
          hit = PtInRect(gEvent.where,&fieldRect);
          if (hit == 0) {
            choice = FindAndTrackButton(gEvent.where);
          }
          else {
            TEClick(gEvent.where,(uint)((gEvent.modifiers & MOD_SHIFT) != MOD_NONE),hTE);
          }
        }
        else if (gEvent.what == KEY_DOWN) {
          key = (uint)gEvent.message & 0xff;
          if (key == 0xd) {
            if (buttons[3].flags == BTN_DEFAULT) {
              choice = 3;
            }
            else {
              choice = 2;
            }
          }
          else if ((((*hTE)->teLength < 8) || (key < 0x20)) || ((*hTE)->selStart != (*hTE)->selEnd))
          {
            if (key != 0x20) {
              if (((__ctype[(int)key] & 3) != 0) && ((__ctype[(int)key] & 2) != 0)) {
                key = toupper(key);
              }
              TEKey(key,hTE);
            }
          }
          else {
            SysBeep();
          }
        }
      }
    }
    switch(choice) {
    case 0:
    case 1:
      gThePort->fgColor = COLOR_DIM;
      FileListPage(choice,&listRect,buttons,&listPos,(SaveFileEntry *)0x0,fileCount,fileList);
      gThePort->fgColor = COLOR_TEXT;
      choice = -1;
      break;
    case 2:
      reply->good = 0;
      break;
    case 3:
      strncpy(reply->name,*(*hTE)->hText,(*hTE)->teLength);
      reply->name[(*hTE)->teLength] = '\0';
      strcat(reply->name,".PIR");
      reply->good = 1;
      hit = FileExists(reply->name);
      if (hit != 0) {
        strcpy(alertText,"Replace existing ");
        strcat(alertText,reply->name);
        strcat(alertText,"?");
        ClearButtonList();
        AVar2 = AlertBox(15,60,alertText,"Yes","No");
        if (AVar2 != ALERT_LEFT) {
          choice = -1;
        }
        SetButtonList(buttons,4);
      }
    }
  }
  TEDeactivate(hTE);
  TEDispose(hTE);
  ClearButtonList();
  FreeFileList(fileList);
  gThePort->fgColor = savedFg;
  if (cursorLevel < 0) {
    HideCursor();
  }
  return;
}


// ===== GetCurrentDirPath @ 000261de

/* buf = "X:\path\" of the current drive and directory.
   [source: filesel.c]
   ---- analysis note:
   Named: builds "X:\path\" of the current drive/dir via GEMDOS Dgetdrv/Dgetpath (writes 'Z',':'
   then path + '\') */

void GetCurrentDirPath(char *buf)

{
  char *buf_00;
  long lVar1;
  int iVar2;
  
  lVar1 = Dgetdrv();
  *buf = (char)lVar1 + 'A';
  buf_00 = buf + 2;
  buf[1] = ':';
  Dgetpath(buf_00,(int)lVar1 + 1);
  iVar2 = strlen(buf_00);
  buf_00[iVar2] = '\\';
  (buf_00 + iVar2)[1] = '\0';
  return;
}


// ===== PromptInsertDisk @ 0002624c

/* "Please insert <what> into drive <drive>.  Click 'Continue' when ready."
   [source: filesel.c]
   ---- analysis note:
   PromptInsertDisk(char *what, char *drive): 'insert <what> in drive <drive>'. */

void PromptInsertDisk(char *what,char *drive)

{
  char str [256];
  
  CloseResFileHandles();
  strcpy(str,"Please insert $1");
  strcat(str,what);
  strcat(str,"$0 into drive $4");
  strcat(str,drive);
  strcat(str,"$0.  Click \'Continue\' when ready.");
  AlertBox(20,80,str,(char *)0x0,"Continue");
  return;
}


// ===== AlertBox @ 000262ce

/* A modal box at (h, v) with the wrapped text and one or two buttons:
   button0 (id 0, left, none when NULL) and button1 (id 1, right, the
   default).  The screen under it is saved and restored, the animations
   pause and the caller's button list is kept.  Returns the button id
   (Return = 1); a click outside the box beeps.
   [source: filesel.c]
   ---- analysis note:
   Modal message box at (h, v) with the wrapped text and up to two buttons: buttons[0] (id 0, bottom
   left, title button0; hidden when button0 is NULL) and buttons[1] (id 1, bottom right, title
   button1, default). Size max(text width, 160) + 20 by lines * 8 + 38; the screen under it is saved
   in the sprite offscreen bitmap and restored. Animations paused, arrow cursor shown, the caller's
   button list saved and restored. Waits for a button (a click outside the box beeps) or Return (=
   1); returns the button id.
   Named: modal message box at (x,y) with wrapped text and one/two buttons, returns pressed button
   (Return = 1); saves/restores screen under it (callers: disk errors, "Can't open the resource
   file") */

AlertButton AlertBox(short h,short v,char *text,char *button0,char *button1)

{
  ColorIndex CVar1;
  bool bVar2;
  short sVar3;
  uint firstChoice;
  short sVar4;
  BitMap *savePtr;
  BitMap save;
  short savedColor;
  short result;
  short savedCount;
  Button *savedList;
  Button buttons [2];
  Rect box;
  short lastLineWidth;
  short lineCount;
  short height;
  short textWidth;
  short width;
  
  bVar2 = gAnimsRunning;
  result = -1;
  CVar1 = gThePort->fgColor;
  sVar3 = GetCursorLevel();
  firstChoice = (uint)(sVar3 < 0);
  SetCursor(gCursors);
  if (firstChoice != 0) {
    ShowCursor();
  }
  gAnimsRunning = false;
  textWidth = WordWrapText(text,&lineCount,&lastLineWidth);
  if (textWidth < 0xa1) {
    textWidth = 0xa0;
  }
  width = textWidth + 20;
  height = lineCount * 8 + 38;
  box.left = h;
  box.top = v;
  box.right = h + width;
  box.bottom = v + height;
  save.bounds.top = 0;
  save.bounds.left = 0;
  save.bounds.right = (box.right + 1) - h;
  save.bounds.bottom = (box.bottom + 1) - v;
  save.rowBytes = (int)(save.bounds.right + 0xfU & 0xfff0) >> 1;
  save.baseAddr = (*gSpriteOffscreen)->baseAddr;
  savePtr = &save;
  SaveScreenBits(&savePtr,h,v);
  FillRectColor(&box,gThePort->bkColor);
  DrawWindowFrame(&box,9);
                    /* BUG (original): DrawWrappedLines is called with only box, text, lineCount (10
                       bytes pushed); firstChoice is read from the caller's stack above the
                       arguments. */
  DrawWrappedLines(&box,text,lineCount,firstChoice);
  buttons[0].rect.bottom = box.bottom + -8;
  buttons[0].rect.top = box.bottom + -24;
  buttons[0].rect.left = box.left + 10;
  buttons[0].rect.right = box.left + 88;
  buttons[1].rect.right = box.right + -10;
  buttons[1].rect.left = box.right + -88;
  buttons[1].rect.top = buttons[0].rect.top;
  buttons[1].rect.bottom = buttons[0].rect.bottom;
  strcpy(buttons[1].title,button1);
  buttons[1].flags = BTN_DEFAULT;
  buttons[1].id = 1;
  if (button0 == (char *)0x0) {
    buttons[0].flags = BTN_HIDDEN;
  }
  else {
    strcpy(buttons[0].title,button0);
    buttons[0].id = 0;
    buttons[0].flags = 0;
  }
  sVar3 = GetButtonList(&savedList);
  SetButtonList(buttons,2);
  gThePort->fgColor = COLOR_TEXT;
  DrawButtonList();
  FlushEvents();
  while (result == -1) {
    sVar4 = GetNextEventHotkeys(-1,&gEvent);
    if (sVar4 != 0) {
      if (gEvent.what == MOUSE_DOWN) {
        LocalToGlobal(&gEvent.where);
        sVar4 = PtInRect(gEvent.where,&box);
        if (sVar4 == 0) {
          SysBeep();
        }
        else {
          result = FindAndTrackButton(gEvent.where);
        }
      }
      else if ((gEvent.what == KEY_DOWN) && ((gEvent.message & 0xffU) == 0xd)) {
        result = 1;
      }
    }
  }
  gThePort->fgColor = CVar1;
  ClearButtonList();
  SetButtonList(savedList,sVar3);
  RestoreScreenBits(&savePtr,box.left,box.top);
  gAnimsRunning = bVar2;
  if (firstChoice != 0) {
    HideCursor();
  }
  return result;
}


// ===== DetectDriveMode @ 000265e0

/* Sets gDriveMode at start-up from the current drive and _nflops.
   [source: filesel.c]
   ---- analysis note:
   Sets gDriveMode at startup: nflops = peekw(0x4A6) (TOS _nflops), drive = Dgetdrv() (GEMDOS 0x19,
   0 = A:, 1 = B:, 2 = C: ...). drive > 1 -> 2 (started from a hard disk); else nflops == 2 -> 1
   (two floppy drives); otherwise gDriveMode keeps its initial 0 (one floppy drive). The decompiled
   C shows an unconditional gDriveMode = 2 because Ghidra cannot see the GEMDOS result in D0 - see
   the listing. */

void DetectDriveMode(void)

{
  int iVar2;
  long lVar1;
  
                    /* nflops = peekw(0x4A6): TOS system variable _nflops, number of floppy drives
                        */
  iVar2 = peekw((int *)&UNK_000004a6);
                    /* Dgetdrv() (GEMDOS 0x19): current drive in D0, 0 = A:, 1 = B:, 2 = C: ... */
  lVar1 = Dgetdrv();
                    /* drive > 1 -> gDriveMode = 2 (hard disk); else nflops == 2 -> 1; else
                       gDriveMode is left at 0 */
  if (lVar1 < 2) {
    if (iVar2 != 2) {
      return;
    }
    gDriveMode = TWO_FLOPPIES;
  }
  else {
    gDriveMode = HARD_DISK;
  }
  return;
}


// ===== IsFloppyMode @ 0002661e

/* 1 when the game runs from floppies.
   [source: filesel.c]
   ---- analysis note:
   Returns 1 when playing from floppies (gDriveMode < 2), else 0. */

short IsFloppyMode(void)

{
  return (short)((int)gDriveMode < 2);
}


// ===== OpenResFileWithDiskPrompt @ 00026636

/* Waits until the resource file fileIndex exists (RES_FILE_BOOT: file A on
   the boot disk), asking for the disk, or on a hard disk explaining and
   quitting.
   [source: filesel.c]
   ---- analysis note:
   Waits until gResFileNames[fileIndex] exists (2 = file 0, asking for the boot disk).
   Hard disk: 'Can't open the resource file ...' and quit. Floppy: drive select and
   PromptInsertDisk(gDiskNames[i],
   gDriveNames[drive]). Returns FileExists's result. */

short OpenResFileWithDiskPrompt(short fileIndex)

{
  int resNo;
  short found;
  long lVar1;
  int diskDrive;
  char msg [256];
  char *fileName;
  short fileNo;
  short drive;
  char *resName;
  
  if (fileIndex == 2) {
    resNo = 0;
  }
  else {
    resNo = fileIndex;
  }
  resName = gResFileNames[resNo];
LAB_00026664:
  do {
    while( true ) {
      found = FileExists(resName);
      if (found != 0) {
        return found;
      }
      if (gDriveMode != HARD_DISK) break;
      strcpy(msg,"Can\'t open the resource file $1");
      strcat(msg,resName);
      strcat(msg,
             "$0 on the hard disk. Copy it from the original game disk to the same hard disk folder as PIRATES.PRG"
            );
      ClearScreen();
      AlertBox(10,20,msg,(char *)0x0,"Quit");
      QuitToDesktop();
      exit(1);
    }
    if (gDriveMode == TWO_FLOPPIES) {
      lVar1 = Dgetdrv();
      if (lVar1 != resNo) {
        Dsetdrv(resNo);
        goto LAB_00026664;
      }
    }
    if (gDriveMode == ONE_FLOPPY) {
      diskDrive = 0;
    }
    else {
      diskDrive = resNo;
    }
    lVar1 = Dgetdrv();
    if (lVar1 != diskDrive) {
      Dsetdrv(diskDrive);
    }
    PromptInsertDisk(gDiskNames[fileIndex],gDriveNames[diskDrive]);
  } while( true );
}


// ===== ShowCenteredMessage @ 00026782

/* msg in a framed box centred on the screen ("Saving game...").
   [source: filesel.c]
   ---- analysis note:
   One-line framed box centred at x 0x9E, y 0x50..0x66 ('Saving game...', 'Loading game...'). */

void ShowCenteredMessage(char *msg)

{
  int byteCount;
  short sVar1;
  Rect box;
  
  byteCount = strlen(msg);
  sVar1 = TextWidth(msg,0,byteCount);
  box.top = 80;
  box.bottom = 102;
  box.left = 158 - (sVar1 + 20) / 2;
  box.right = box.left + sVar1 + 20;
  FillRectColor(&box,gThePort->bkColor);
  sVar1 = RandomFrameStyle();
  DrawWindowFrame(&box,sVar1);
  MoveTo(box.left + 10,box.bottom + -8);
  DrawCString(msg);
  return;
}


// ===== DiskErrorAlert @ 00026830

/* The TOS critical-error handler (etv_critic): explains a write-protected
   disk or a drive that does not respond, and asks for a retry.  GEMDOS is
   not re-entrant, so the key polling of GetOSEvent is off meanwhile.
   [source: filesel.c]
   ---- analysis note:
   TOS critical-error handler (etv_critic, BIOS Setexc 0x101 in InitSystem): err -13 'This disk is
   write protected...', else 'This drive is not responding...'; AlertBox 'Continue'; returns 0x10000
   = retry.
   gGemdosKeyPoll is 0 meanwhile (GEMDOS is not re-entrant). */

long DiskErrorAlert(short err,short drive)

{
  char *text;
  
  if (err == -0xd) {
    text = 
    "This disk is write protected. Make sure the write-protect tab is closed before continuing.";
  }
  else {
    text = 
    "This drive is not responding. Be sure a formatted disk is in the drive before continuing.";
  }
  gGemdosKeyPoll = 0;
  AlertBox(10,50,text,(char *)0x0,"Continue");
  gGemdosKeyPoll = 1;
  return 0x10000;
}


// ===== TEHideCaret @ 00026884

/* Erases the caret line at selRect.left in the background colour.
   [source: textedit.c]
   ---- analysis note:
   Draws the caret line (selRect.left, viewRect.top..bottom) in bkColor; caretState = 0. */

void TEHideCaret(TERec *te)

{
  ColorIndex CVar1;
  
  CVar1 = gThePort->fgColor;
  gThePort->fgColor = gThePort->bkColor;
  MoveTo((te->selRect).left,(te->viewRect).top);
  LineTo((te->selRect).left,(te->viewRect).bottom);
  gThePort->fgColor = CVar1;
  te->caretState = 0;
  return;
}


// ===== TEShowCaret @ 000268e2

/* Draws the caret line at selRect.left.
   [source: textedit.c]
   ---- analysis note:
   Draws the caret line in colour 9; caretState = 1. */

void TEShowCaret(TERec *te)

{
  ColorIndex CVar1;
  
  CVar1 = gThePort->fgColor;
  gThePort->fgColor = COLOR_TEXT;
  MoveTo((te->selRect).left,(te->viewRect).top);
  LineTo((te->selRect).left,(te->viewRect).bottom);
  gThePort->fgColor = CVar1;
  te->caretState = 1;
  return;
}


// ===== TEShowSelection @ 0002693c

/* Shows the caret, or inverts the selected range.
   [source: textedit.c]
   ---- analysis note:
   caretMode 0: InvertRect(selRect); else TEShowCaret. */

void TEShowSelection(TERec *te)

{
  if (te->caretMode == 0) {
    InvertRect(&te->selRect);
  }
  else {
    TEShowCaret(te);
  }
  return;
}


// ===== TEHideSelection @ 00026968

/* Hides the caret, or inverts the selected range back.
   [source: textedit.c]
   ---- analysis note:
   caretMode 0: InvertRect(selRect) again; else TEHideCaret. */

void TEHideSelection(TERec *te)

{
  if (te->caretMode == 0) {
    InvertRect(&te->selRect);
  }
  else {
    TEHideCaret(te);
  }
  return;
}


// ===== TECalcSelection @ 00026994

/* Works out selRect from selStart and selEnd.  A selection that runs past
   the last character extends to the right edge of the field.
   [source: textedit.c]
   ---- analysis note:
   selRect.left = selRect.right = viewRect.left + TextWidth(text, 0, selStart) - 1, caretMode = 1;
   with a range: caretMode = 0 and selRect.right += TextWidth(selStart .. selEnd), or viewRect.right
   when
   selEnd == teLength + 1. */

void TECalcSelection(TERec *te)

{
  short *psVar1;
  int iVar2;
  short sVar3;
  
  sVar3 = TextWidth(*te->hText,0,te->selStart);
  iVar2 = (te->viewRect).left + sVar3 + -1;
  (te->selRect).left = iVar2;
  (te->selRect).right = iVar2;
  te->caretMode = 1;
  if (te->selStart != te->selEnd) {
    te->caretMode = 0;
    if (te->teLength + 1 == te->selEnd) {
      (te->selRect).right = (te->viewRect).right;
    }
    else {
      sVar3 = TextWidth(*te->hText,te->selStart,te->selEnd - te->selStart);
      psVar1 = &(te->selRect).right;
      *psVar1 = sVar3 + *psVar1;
    }
  }
  return;
}


// ===== TENew @ 00026a0c

/* A new, empty field in rect, with its record and text locked.
   [source: textedit.c]
   ---- analysis note:
   NewHandle(0x2A), locked: viewRect = selRect top/bottom = rect, selStart = selEnd = teLength = 0,
   caretState 0, hText = NewHandle(0x29) (locked), caretTime = gVblCount. */

TEHandle TENew(Rect *rect)

{
  TERec *pTVar1;
  long lVar2;
  short sVar3;
  TEHandle h;
  Handle ppcVar4;
  
  h = (TEHandle)NewHandle(0x2a);
  HLock((Handle)h);
  pTVar1 = *h;
  sVar3 = rect->bottom;
  (pTVar1->viewRect).right = rect->right;
  (pTVar1->viewRect).bottom = sVar3;
  sVar3 = rect->top;
  (pTVar1->viewRect).left = rect->left;
  (pTVar1->viewRect).top = sVar3;
  (pTVar1->selRect).top = (pTVar1->viewRect).top;
  (pTVar1->selRect).bottom = (pTVar1->viewRect).bottom;
  pTVar1->teLength = 0;
  pTVar1->caretState = 0;
  pTVar1->selEnd = 0;
  pTVar1->selStart = 0;
  ppcVar4 = NewHandle(0x29);
  pTVar1->hText = ppcVar4;
  HLock(pTVar1->hText);
  lVar2 = gVblCount;
  pTVar1->caretTime = lVar2;
  return h;
}


// ===== TESetText @ 00026a90

/* Replaces the text with the first length (at most 40) characters of text.
   [source: textedit.c]
   ---- analysis note:
   Copies min(length, 40) characters (strncpy) into hText; selStart = selEnd = teLength = n;
   TECalcSelection. */

void TESetText(char *text,long length,TEHandle hTE)

{
  TERec *te;
  
  te = *hTE;
  if (length < 0x28) {
  }
  else {
    length._2_2_ = 0x28;
  }
  strncpy(*te->hText,text,length._2_2_);
  te->selEnd = length._2_2_;
  te->selStart = length._2_2_;
  te->teLength = length._2_2_;
  TECalcSelection(te);
  return;
}


// ===== TEUpdate @ 00026aea

/* Draws the whole text.  rUpdate is not used.
   [source: textedit.c]
   ---- analysis note:
   Draws the whole text at (viewRect.left, viewRect.bottom - 1). rUpdate is not used. */

void TEUpdate(Rect *rUpdate,TEHandle hTE)

{
  TERec *pTVar1;
  
  pTVar1 = *hTE;
  MoveTo((pTVar1->viewRect).left,(pTVar1->viewRect).bottom + -1);
  DrawText(gThePort,*pTVar1->hText,pTVar1->teLength);
  return;
}


// ===== TEActivate @ 00026b28

/* TEShowSelection(*hTE). */

void TEActivate(TEHandle hTE)

{
  TEShowSelection(*hTE);
  return;
}


// ===== TESetSelect @ 00026b3e

/* Selects selStart .. selEnd; selEnd is cut to one past the last character.
   [source: textedit.c]
   ---- analysis note:
   selStart = selStart; selEnd = min(selEnd, teLength + 1); TECalcSelection. (Words, not longs.) */

void TESetSelect(short selStart,short selEnd,TEHandle hTE)

{
  TERec *te;
  
  te = *hTE;
  te->selStart = selStart;
  if (te->teLength + 1 < selEnd) {
    selEnd = te->teLength + 1;
  }
  te->selEnd = selEnd;
  TECalcSelection(te);
  return;
}


// ===== TEIdle @ 00026b7c

/* Blinks the caret every 30 VBLs.
   [source: textedit.c]
   ---- analysis note:
   In caret mode: once gVblCount >= caretTime, toggles the caret and sets caretTime += 30. */

void TEIdle(TEHandle hTE)

{
  TERec *te;
  ulong uVar1;
  
  te = *hTE;
  if (te->caretMode != 0) {
    uVar1 = gVblCount;
    if ((ulong)te->caretTime <= uVar1) {
      if (te->caretState == 0) {
        TEShowCaret(te);
      }
      else {
        TEHideCaret(te);
      }
      te->caretTime = uVar1 + 0x1e;
    }
  }
  return;
}


// ===== TEDeleteSelection @ 00026bcc

/* Removes the characters selStart .. selEnd - 1.
   [source: textedit.c]
   ---- analysis note:
   Removes selStart .. selEnd from the text; teLength -= the count. */

void TEDeleteSelection(TERec *te)

{
  int iVar1;
  int iVar2;
  char *pcVar3;
  Ptr pcVar4;
  
  iVar1 = te->selEnd - te->selStart;
  iVar2 = te->teLength;
  pcVar4 = *te->hText;
  te->teLength = te->teLength - iVar1;
  pcVar3 = pcVar4 + te->selStart + iVar1;
  pcVar4 = pcVar4 + te->selStart;
  iVar2 = iVar2 - te->selEnd;
  while (iVar2 != 0) {
    *pcVar4 = *pcVar3;
    pcVar3 = pcVar3 + 1;
    pcVar4 = pcVar4 + 1;
    iVar2 = iVar2 + -1;
  }
  return;
}


// ===== TEInsertChar @ 00026c1a

/* Inserts ch at the caret, or replaces the selected range by ch.
   [source: textedit.c]
   ---- analysis note:
   Caret: inserts ch at selStart (shifting the tail right, teLength + 1). Range: replaces the
   first selected character with ch and deletes the rest. */

void TEInsertChar(short ch,TERec *te)

{
  int iVar1;
  int iVar2;
  int iVar3;
  char *pcVar4;
  Ptr pcVar5;
  char *pcVar6;
  
  iVar1 = te->selEnd - te->selStart;
  iVar3 = te->teLength - te->selEnd;
  iVar2 = iVar1 + -1;
  if (iVar1 == 0) {
    pcVar4 = *te->hText + te->teLength;
    pcVar6 = pcVar4;
    while( true ) {
      pcVar4 = pcVar4 + -1;
      if (iVar3 == 0) break;
      *pcVar6 = *pcVar4;
      pcVar6 = pcVar6 + -1;
      iVar3 = iVar3 + -1;
    }
    *pcVar6 = (char)ch;
    te->teLength = te->teLength + 1;
  }
  else {
    pcVar5 = *te->hText + te->selStart;
    *pcVar5 = (char)ch;
    if (iVar2 != 0) {
      pcVar4 = pcVar5 + 1 + iVar2;
      pcVar5 = pcVar5 + 1;
      while (iVar3 != 0) {
        *pcVar5 = *pcVar4;
        pcVar4 = pcVar4 + 1;
        pcVar5 = pcVar5 + 1;
        iVar3 = iVar3 + -1;
      }
      te->teLength = te->teLength - iVar2;
    }
  }
  return;
}


// ===== TEEraseFromCaret @ 00026cac

/* Clears the field from the caret to its right edge.
   [source: textedit.c]
   ---- analysis note:
   Fills (selRect.left, viewRect.top) .. viewRect.bottom-right with bkColor. */

void TEEraseFromCaret(TERec *te)

{
  undefined2 uVar1;
  Rect area;
  
  area.right = (te->viewRect).right;
  area.bottom = (te->viewRect).bottom;
  uVar1 = (te->viewRect).top;
  area.left = (te->selRect).left;
  area.top = uVar1;
  FillRectColor(&area,gThePort->bkColor);
  return;
}


// ===== TEDrawFromCaret @ 00026ce2

/* Draws the text from the caret on.
   [source: textedit.c]
   ---- analysis note:
   Draws text[selStart .. teLength] at (selRect.left + 1, viewRect.bottom - 1). */

void TEDrawFromCaret(TERec *te)

{
  MoveTo((te->selRect).left + 1,(te->viewRect).bottom + -1);
  DrawText(gThePort,*te->hText + te->selStart,te->teLength - te->selStart);
  return;
}


// ===== TEKey @ 00026d32

/* Handles a key: letters, digits, '_' and ' ' are inserted, backspace
   deletes.  Leaves 1 in D0 when the key was taken (there is no return
   statement: the callers read the caretMode store's register).
   [source: textedit.c]
   ---- analysis note:
   Accepts letters / digits (_ctype & 0x0B), backspace (8), '_' and ' '; returns 1 if handled.
   selEnd = min(selEnd, teLength). Backspace in caret mode deletes the character before the caret.
   Redraws from
   the caret and shows the caret (caretMode = 1). No length check: the callers cap it (AskFamilyName
   11 characters,
   SaveFileSelector 8 for a file name, upper-cased). */

short TEKey(short key,TEHandle hTE)

{
  TERec *te;
  short sVar1;
  
  te = *hTE;
  if (((((__ctype[key] & 0xb) != 0) || (key == 8)) || (key == 0x5f)) || (sVar1 = 0, key == 0x20)) {
    if (te->selEnd < te->teLength) {
      sVar1 = te->selEnd;
    }
    else {
      sVar1 = te->teLength;
    }
    te->selEnd = sVar1;
    if (key == 8) {
      if ((te->caretMode != 0) && (te->selStart != 0)) {
        te->selStart = te->selStart + -1;
      }
      TEDeleteSelection(te);
      te->selEnd = te->selStart;
      TECalcSelection(te);
      TEEraseFromCaret(te);
      TEDrawFromCaret(te);
    }
    else {
      TEInsertChar(key,te);
      te->selEnd = te->selStart + 1;
      TECalcSelection(te);
      TEEraseFromCaret(te);
      TEDrawFromCaret(te);
      te->selStart = te->selEnd;
      (te->selRect).left = (te->selRect).right;
    }
    TEShowCaret(te);
    sVar1 = 1;
    te->caretMode = 1;
  }
  return sVar1;
}


// ===== TEPixelToChar @ 00026e20

/* The character index under the screen column x.
   [source: textedit.c]
   ---- analysis note:
   Character index under x, walking CharWidth from viewRect.left + width(text[0]) - 3. */

short TEPixelToChar(short x,TERec *te)

{
  int iVar1;
  short sVar2;
  int iVar3;
  int iVar4;
  char *pcVar5;
  
  pcVar5 = *te->hText;
  sVar2 = CharWidth((int)*pcVar5);
  iVar3 = 0;
  iVar1 = te->teLength;
  for (iVar4 = (te->viewRect).left + sVar2 + -3;
      (pcVar5 = pcVar5 + 1, iVar3 < iVar1 && (iVar4 <= x)); iVar4 = sVar2 + iVar4) {
    sVar2 = CharWidth((int)*pcVar5);
    iVar3 = iVar3 + 1;
  }
  return iVar3;
}


// ===== TEClick @ 00026e76

/* Puts the caret under the click.  extend is not used.
   [source: textedit.c]
   ---- analysis note:
   If there is text: hides the selection, caret = TEPixelToChar(pt.h), TECalcSelection, TEShowCaret.
   extend is not used. */

void TEClick(Point pt,short extend,TEHandle hTE)

{
  TERec *te;
  short sVar1;
  
  te = *hTE;
  if (te->teLength != 0) {
    TEHideSelection(te);
    sVar1 = TEPixelToChar(pt.h,te);
    te->selEnd = sVar1;
    te->selStart = sVar1;
    TECalcSelection(te);
    TEShowCaret(te);
  }
  return;
}


// ===== TEGetText @ 00026ec2

/* Returns (*hTE)->hText. */

Handle TEGetText(TEHandle hTE)

{
  return (*hTE)->hText;
}


// ===== TEDeactivate @ 00026ed4

/* TEHideSelection(*hTE). */

void TEDeactivate(TEHandle hTE)

{
  TEHideSelection(*hTE);
  return;
}


// ===== TEDispose @ 00026eea

/* Disposes hText and the record. */

void TEDispose(TEHandle hTE)

{
  DisposeHandle((*hTE)->hText);
  DisposeHandle((Handle)hTE);
  return;
}


// ===== GetCStr @ 00026f10

/* The CStr resource id, loaded.
   [source: strbtn.c]
   ---- analysis note:
   Named: GetResource('CStr', id) and loads it if purged; returns the handle */

Handle GetCStr(CStrId id)

{
  CStrResource **res;
  
  res = (CStrResource **)GetResource(RT_CSTR,id);
  if (*res == (CStrResource *)0x0) {
    LoadResource((Handle)res);
  }
  return (Handle)res;
}


// ===== FormatIndString @ 00026f46

/* Copies string index of the CSt# list listId into buf and returns buf;
   buf = "" and NULL when the list or the string does not exist.
   [source: strbtn.c]
   ---- analysis note:
   Copies string `index` of CSt# list listId into buf and returns buf; buf = "" and NULL if the list
   or entry
   is missing. No formatting and no varargs: words pushed before a call belong to the formatter
   called next
   (FormatCString / FormatHandle / ShowCStrWindowFormatted / ShowCStrMenuFormatted). */

char * FormatIndString(char *buf,CStListId listId,short index)

{
  char cVar1;
  int iVar2;
  CStListResource **res;
  char *pcVar3;
  char *s2;
  
  res = (CStListResource **)GetResource(RT_CSTL,listId);
  if (res != (CStListResource **)0x0) {
    if (*res == (CStListResource *)0x0) {
      LoadResource((Handle)res);
    }
    if ((-1 < index) && (index < (*res)->count)) {
      s2 = (*res)->strings;
      while (iVar2 = index + -1, pcVar3 = s2, index != 0) {
        do {
          s2 = pcVar3 + 1;
          cVar1 = *pcVar3;
          pcVar3 = s2;
          index = iVar2;
        } while (cVar1 != '\0');
      }
      strcpy(buf,s2);
      return buf;
    }
  }
  *buf = '\0';
  return (char *)0x0;
}


// ===== DrawCString @ 00026fce

/* Draws s at the pen.
   [source: strbtn.c]
   ---- analysis note:
   Named: draws a NUL-terminated string at the pen position (strlen + DrawText) */

void DrawCString(char *s)

{
  int len;
  
  len = strlen(s);
  DrawText(gThePort,s,len);
  return;
}


// ===== FormatCaptainName @ 00026ff8

/* The name of captain id: bit 7 clear, "<rank> <name>" with the rank from
   bits 0-2 and the name index from bits 3-6 in the current name list; bit 7
   set, a name from the next list.
   [source: strbtn.c]
   ---- analysis note:
   Named: "<rank> <surname>": bit7 clear -> CSt#4 rank ((id&7)+2) + surname list 0x3e4c7 index
   id>>3; bit7 set -> name from list 0x3e4c7+1 */

void FormatCaptainName(ushort id,char *buf)

{
  int iVar1;
  ulong uVar2;
  
  if ((id & 0x80) == 0) {
    FormatIndString(buf,CSTL_RANK_TITLES,(id & 7) + 2);
    strcat(buf,s__00037b76);
    uVar2 = (ulong)CONCAT12(gNameListSel,(int)id >> 3);
    iVar1 = strlen(buf);
    buf = buf + iVar1;
  }
  else {
    uVar2 = CONCAT22(gNameListSel + 1,(int)(id & 0x7f) >> 3) & 0x3ffff;
  }
  FormatIndString(buf,(CStListId)(uVar2 >> 0x10),(short)uVar2);
  return;
}


// ===== AppendHandleToString @ 00027088

/* Appends the string in src to the string in dst.
   [source: strbtn.c]
   ---- analysis note:
   Named: strips the trailing NUL of a string handle and appends another handle (HandAndHand) */

void AppendHandleToString(Handle dst,Handle src)

{
  Size SVar1;
  
  SVar1 = GetHandleSize(dst);
  if (SVar1 != 0) {
    SetHandleSize(dst,SVar1 + -1);
  }
  HandAndHand(src,dst);
  return;
}


// ===== AppendCStringToHandle @ 000270ca

/* Appends s to the string in h.
   [source: strbtn.c]
   ---- analysis note:
   Named: strips the trailing NUL of a string handle and appends a C string incl. NUL (PtrAndHand)
    */

void AppendCStringToHandle(Handle h,char *s)

{
  Size SVar1;
  int iVar2;
  
  SVar1 = GetHandleSize(h);
  if (SVar1 != 0) {
    SetHandleSize(h,SVar1 + -1);
  }
  iVar2 = strlen(s);
  PtrAndHand(s,h,(long)iVar2 + 1);
  return;
}


// ===== FormatHandle @ 00027120

/* A new handle: the format string in format with its arguments expanded.
   [source: strbtn.c]
   ---- analysis note:
   Named: copies a format-string handle (HandToHand) and expands %-args into a new handle */

Handle FormatHandle(Handle format,...)

{
  undefined2 uStack00000008;
  Handle result;
  
  result = format;
  HandToHand(&result);
  HLock(format);
  ExpandFormatArgs(result,*format,&uStack00000008);
  HUnlock(format);
  return result;
}


// ===== FormatCString @ 00027174

/* A new handle: format with its arguments expanded.
   [source: strbtn.c]
   ---- analysis note:
   Named: copies a C format string into a new handle (PtrToHand) and expands %-args */

Handle FormatCString(char *format,...)

{
  int iVar1;
  undefined2 uStack00000008;
  Handle result;
  
  iVar1 = strlen(format);
  PtrToHand(format,&result,(long)iVar1 + 1);
  ExpandFormatArgs(result,format,&uStack00000008);
  return result;
}


// ===== ExpandFormatArgs @ 000271c0

/* Replaces each conversion of format (already copied into dst) by its
   argument from args:
    %s string %d int  %u unsigned %l long
    %h handle %n captain id %c char  %% a '%'
   %d / %u of 0 followed by '0' are deleted.  An unknown conversion stays in
   dst; Munger then meets it first for the next one and loops for ever.
   [source: strbtn.c]
   ---- analysis note:
   Named: printf-like formatter: finds the next '%' and dispatches through the 9-entry table at
   0x31fdc (%s %d %u %h %c %n ...)
   An unknown %x is skipped (default entry 0x271D4) and stays in dst; the search for the next known
   conversion then meets it first and Munger loops for ever (partial match, see Munger). */

void ExpandFormatArgs(Handle dst,char *format,void *args)

{
  Handle h;
  int n;
  FormatCase *fc;
  uint *nextArg;
  char *p;
  char *ptr1;
  long len2;
  char conv;
  char buf [256];
  Handle hArg;
  char *str;
  long num;
  long pos;
  
  pos = 0;
override_jmp_00027206_case_8:
  for (; (*format != '\0' && (*format != '%')); format = format + 1) {
  }
  p = format + 1;
  if (*format == '\0') {
    return;
  }
  format = format + 2;
  fc = gFormatCases;
  n = 8;
  while (((int)*p != fc->conv && (n = n + -1, n != -1))) {
    fc = fc + 1;
  }
                    /* WARNING: Switch is manually overridden */
  switch(fc->handler) {
  case (void *)0x271d4:
    goto override_jmp_00027206_case_8;
  case (void *)0x2720a:
    nextArg = (uint *)((long)args + 4);
    p = *(char **)args;
    if (p == (char *)0x0) {
      len2 = 0;
      p = (char *)0xffffffff;
      ptr1 = s__s_00037b78;
    }
    else {
      n = strlen(p);
      len2 = (long)n;
      ptr1 = s__s_00037b7b;
    }
    break;
  case (void *)0x27260:
    nextArg = (uint *)((long)args + 2);
    if ((*(uint *)args == 0) && (*format == '0')) {
      len2 = 0;
      p = (char *)0xffffffff;
      ptr1 = s__d_00037b7e;
    }
    else {
      NumToString((long)(int)*(uint *)args,buf);
      n = strlen(buf);
      len2 = (long)n;
      p = buf;
      ptr1 = s__d_00037b81;
    }
    break;
  case (void *)0x272c0:
    nextArg = (uint *)((long)args + 2);
    if ((*(uint *)args == 0) && (*format == '0')) {
      len2 = 0;
      p = (char *)0xffffffff;
      ptr1 = s__u_00037b84;
    }
    else {
      NumToString((ulong)*(uint *)args,buf);
      n = strlen(buf);
      len2 = (long)n;
      p = buf;
      ptr1 = s__u_00037b87;
    }
    break;
  case (void *)0x27322:
    nextArg = (uint *)((long)args + 4);
    NumToString(*(long *)args,buf);
    n = strlen(buf);
    len2 = (long)n;
    p = buf;
    ptr1 = s__l_00037b8a;
    break;
  case (void *)0x27358:
    nextArg = (uint *)((long)args + 4);
    h = *(Handle *)args;
    if ((h != (Handle)0x0) && (*h != (Ptr)0x0)) {
      HLock(h);
      n = strlen(*h);
      pos = Munger(dst,pos,s__h_00037b90,2,*h,(long)n);
      HUnlock(h);
      args = nextArg;
      goto override_jmp_00027206_case_8;
    }
    len2 = 0;
    p = (char *)0xffffffff;
    ptr1 = s__h_00037b8d;
    break;
  case (void *)0x273d6:
    nextArg = (uint *)((long)args + 2);
    FormatCaptainName(*(ushort *)args,buf);
    n = strlen(buf);
    len2 = (long)n;
    p = buf;
    ptr1 = s__n_00037b93;
    break;
  case (void *)0x2740c:
    nextArg = (uint *)((long)args + 2);
    buf[0] = (char)*(uint *)args;
    len2 = 1;
    p = buf;
    ptr1 = s__c_00037b96;
    break;
  case (void *)0x2742e:
    len2 = 1;
    p = s___00037b9c;
    ptr1 = s____00037b99;
    nextArg = args;
  }
  pos = Munger(dst,pos,ptr1,2,p,len2);
  args = nextArg;
  goto override_jmp_00027206_case_8;
}


// ===== ShowCStrMenuFormatted @ 0002744e

/* Shows CStr cstrId, formatted with the arguments, as a menu at (x, y);
   returns the chosen line, or -1 when the CStr does not exist.
   [source: strbtn.c]
   ---- analysis note:
   Formats CStr cstrId with the printf-style arguments (GetCStr, HandToHand, ExpandFormatArgs) and
   shows it with ShowTextMenu at (x, y); returns the chosen line, or -1 if the CStr does not exist.
    */

short ShowCStrMenuFormatted(short x,short y,CStrId cstrId,...)

{
  Handle h;
  short choice;
  undefined2 uStack0000000a;
  Handle copy;
  
  h = GetCStr(cstrId);
  if (h == (Handle)0x0) {
    choice = -1;
  }
  else {
    copy = h;
    HandToHand(&copy);
    HLock(h);
    ExpandFormatArgs(copy,*h,&uStack0000000a);
    HUnlock(h);
    HLock(copy);
    choice = ShowTextMenu(x,y,*copy);
    DisposeHandle(copy);
  }
  return choice;
}


// ===== ShowCStrWindowFormatted @ 000274ea

/* Shows CStr cstrId, formatted with the arguments, as a text window at
   (x, y).  Returns -1 when the CStr does not exist (nothing otherwise).
   [source: strbtn.c]
   ---- analysis note:
   Formats CStr cstrId with the printf-style arguments (GetCStr, HandToHand, ExpandFormatArgs) and
   shows it with ShowTextWindow at (x, y). No result: D0 = -1 if the CStr is missing (0x27502),
   otherwise undefined; callers ignore it. */

void ShowCStrWindowFormatted(short x,short y,CStrId cstrId,...)

{
  Handle sp;
  undefined2 uStack0000000a;
  Handle copy;
  
  sp = GetCStr(cstrId);
  if (sp != (Handle)0x0) {
    copy = sp;
    HandToHand(&copy);
    HLock(sp);
    ExpandFormatArgs(copy,*sp,&uStack0000000a);
    HUnlock(sp);
    HLock(copy);
    ShowTextWindow(x,y,*copy);
    DisposeHandle(copy);
  }
  return;
}


// ===== ConfirmAction @ 0002757e

/* A yes/no menu (CStr 144) around CStr id: 1 for "Yes".
   [source: strbtn.c]
   ---- analysis note:
   Named: shows CStr 0x90 "Are you sure you want to %h? Yes No" with the given CStr as argument at
   (0x50,0x88); returns 1 when the first choice (0) was taken */

short ConfirmAction(CStrId cstrId)

{
  Handle ppcVar1;
  YesNo choice;
  
  ppcVar1 = GetCStr(cstrId);
  choice = ShowCStrMenuFormatted(80,136,CSTR_SURE_WANT,(int)((ulong)ppcVar1 >> 0x10),(int)ppcVar1);
  return (short)(choice == MENU_YES);
}


// ===== GetNextEventHotkeys @ 000275b4

/* GetNextEvent that also handles the global keys: Alternate-Q quits,
   Alternate-M switches the music on or off.
   [source: strbtn.c]
   ---- analysis note:
   Named: GetNextEvent wrapper that also handles Alt-Q (quit: sound off + exit) and Alt-M (toggles
   music flag 0x321bc) */

short GetNextEventHotkeys(short mask,EventRecord *ev)

{
  short hasEvent;
  uint uVar1;
  
  AnimateScenes();
  hasEvent = GetNextEvent(mask,ev);
  if ((hasEvent != 0) && (ev->what == KEY_DOWN)) {
    uVar1 = (uint)ev->message & 0xff;
    if (((uVar1 == L'Q') || (uVar1 == L'q')) && ((ev->modifiers & MOD_ALTERNATE) != MOD_NONE)) {
      QuitToDesktop();
      QuitGame();
    }
    else if (((uVar1 == L'M') || (uVar1 == L'm')) && ((ev->modifiers & MOD_ALTERNATE) != MOD_NONE))
    {
      if (gMusicOn == MUSIC_ON) {
        gMusicOn = MUSIC_OFF;
      }
      else {
        gMusicOn = MUSIC_ON;
      }
    }
  }
  return hasEvent;
}


// ===== SaveScreenBits @ 00027652

/* Copies the screen at (h, v) into the bitmap *bits.
   [source: strbtn.c]
   ---- analysis note:
   Copies the screen area at (h, v), the size of (*bits)->bounds, into *bits (CopyBits from
   gThePort, cursor hidden). */

void SaveScreenBits(BitMap **bits,short h,short v)

{
  HideCursor();
  CopyBits(&gThePort->portBits,h,v,*bits,0,0,((*bits)->bounds).right,((*bits)->bounds).bottom);
  ShowCursor();
  return;
}


// ===== RestoreScreenBits @ 0002769c

/* Copies the bitmap *bits back to the screen at (h, v).
   [source: strbtn.c]
   ---- analysis note:
   Copies *bits back to the screen at (h, v) (CopyBits to gThePort, cursor hidden). */

void RestoreScreenBits(BitMap **bits,short h,short v)

{
  HideCursor();
  CopyBits(*bits,0,0,&gThePort->portBits,h,v,((*bits)->bounds).right,((*bits)->bounds).bottom);
  ShowCursor();
  return;
}


// ===== PreloadResource @ 000276e6

/* Loads resource (type, id) unless it is in memory.
   [source: strbtn.c]
   ---- analysis note:
   Named: GetResource(type,id) and LoadResource if not in memory (used with 'Anim'/'CStr') */

void PreloadResource(ResType res,short id)

{
  Handle theResource;
  
  theResource = GetResource(res,id);
  if ((theResource != (Handle)0x0) && (*theResource == (Ptr)0x0)) {
    LoadResource(theResource);
  }
  return;
}


// ===== LoadResourceNoPurge @ 00027718

/* Loads resource (type, id) and makes it unpurgeable.
   [source: strbtn.c]
   ---- analysis note:
   Named: loads a resource and marks it non-purgeable (HNoPurge) */

void LoadResourceNoPurge(ResType type,short id)

{
  Handle theResource;
  
  AnimateScenes();
  theResource = GetResource(type,id);
  if (theResource != (Handle)0x0) {
    if (*theResource == (Ptr)0x0) {
      LoadResource(theResource);
    }
    HNoPurge(theResource);
  }
  return;
}


// ===== ReleaseResourceById @ 0002775c

/* Unlocks resource (type, id) and makes it purgeable.
   [source: strbtn.c]
   ---- analysis note:
   Named: GetResource then HUnlock + HPurge (marks it purgeable again) */

void ReleaseResourceById(ResType type,short id)

{
  Handle h;
  
  h = GetResource(type,id);
  if (h != (Handle)0x0) {
    HUnlock(h);
    HPurge(h);
  }
  return;
}


// ===== FrameRoundRect @ 00027792

/* Outlines r with the corners cut off.
   [source: strbtn.c]
   ---- analysis note:
   Named: draws a rectangle outline with cut (rounded) corners using MoveTo/LineTo */

void FrameRoundRect(Rect *r)

{
  MoveTo(r->left,r->top + 1);
  LineTo(r->left,r->bottom + -1);
  MoveTo(r->left + 1,r->bottom);
  LineTo(r->right + -1,r->bottom);
  MoveTo(r->right,r->bottom + -1);
  LineTo(r->right,r->top + 1);
  MoveTo(r->right + -1,r->top);
  LineTo(r->left + 1,r->top);
  return;
}


// ===== ShowSingleButton @ 0002783a

/* Sets up the single button in r with the title CStr titleId, and draws it.
   [source: strbtn.c]
   ---- analysis note:
   Named: sets up the single button at 0x37e50 (rect + CStr title) and draws it */

void ShowSingleButton(Rect *r,CStrId titleCStr)

{
  Handle strH;
  
  strH = GetCStr(titleCStr);
  if (strH != (Handle)0x0) {
    strcpy(gSingleButton.title,*strH);
  }
  gSingleButton.rect.right = r->right;
  gSingleButton.rect.bottom = r->bottom;
  gSingleButton.rect.left = r->left;
  gSingleButton.rect.top = r->top;
  gSingleButton.flags = BTN_DEFAULT;
  DrawButton(&gSingleButton);
  return;
}


// ===== PtInSingleButton @ 00027894

/* PtInRect(pt, &gSingleButton.rect): 1 if pt is on the one-button dialog's button.
   Named: PtInRect(pt, button 0x37e50) */

short PtInSingleButton(Point pt)

{
  short sVar1;
  
  sVar1 = PtInRect(pt,&gSingleButton.rect);
  return sVar1;
}


// ===== TrackSingleButton @ 000278ae

/* TrackButton(&gSingleButton, pt): tracks the mouse on the one-button dialog's button, 1 if
   released inside.
   Named: TrackButton on the single button 0x37e50 */

short TrackSingleButton(Point pt)

{
  short sVar1;
  
  sVar1 = TrackButton(&gSingleButton,pt);
  return sVar1;
}


// ===== MaybeDisposeSingleButton @ 000278c8

/* Empty (called after single-button dialogs). */

void MaybeDisposeSingleButton(void)

{
  return;
}


// ===== SetButtonHilite @ 000278d0

/* Gives b new flags and redraws it.
   [source: strbtn.c]
   ---- analysis note:
   If b->flags != flags: undoes the frame inset (-2 for a default button, else -1), sets flags,
   DrawButton(b). Flags: 0 normal, 1 default (double frame), 2 dimmed, 4 hidden. */

void SetButtonHilite(Button *b,ButtonFlags flags)

{
  short dh;
  short dv;
  
  if (b->flags != flags) {
    if (b->flags == BTN_DEFAULT) {
      dv = -2;
      dh = -2;
    }
    else {
      dv = -1;
      dh = -1;
    }
    InsetRect(&b->rect,dh,dv);
    b->flags = flags;
    DrawButton(b);
  }
  return;
}


// ===== DrawButton @ 0002791c

/* Draws b: filled, with cut corners (a double frame for the default
   button) and the title centred.  The frame insets the rect.
   [source: strbtn.c]
   ---- analysis note:
   Named: draws a button: fill, rounded frame, optional double frame, centred title (+0xc); flags
   +0xa: 1 default, 2 dimmed, 4 hidden */

void DrawButton(Button *b)

{
  ColorIndex CVar1;
  char *s;
  ColorIndex CVar2;
  int byteCount;
  short sVar3;
  
  s = b->title;
  if ((b->flags & BTN_HIDDEN) == 0) {
    CVar1 = gThePort->fgColor;
    if ((b->flags & BTN_DIMMED) == 0) {
      CVar2 = COLOR_TEXT;
    }
    else {
      CVar2 = COLOR_DIM;
    }
    gThePort->fgColor = CVar2;
    FillRectColor(&b->rect,gThePort->bkColor);
    FrameRoundRect(&b->rect);
    if ((b->flags & BTN_DEFAULT) != 0) {
      InsetRect(&b->rect,1,1);
      FrameRect(&b->rect);
    }
    InsetRect(&b->rect,1,1);
    byteCount = strlen(s);
    sVar3 = TextWidth(s,0,byteCount);
    MoveTo((b->rect).left + (((b->rect).right - (b->rect).left) - sVar3 >> 1),
           (b->rect).top + (((b->rect).bottom - (b->rect).top) + -8 >> 1) + 7);
    DrawCString(s);
    gThePort->fgColor = CVar1;
  }
  return;
}


// ===== ButtonHit @ 00027a22

/* 1 if pt is in b and b is neither dimmed nor hidden.
   [source: strbtn.c]
   ---- analysis note:
   Named: returns 1 if the point is inside an enabled, visible button */

short ButtonHit(Button *b,Point pt)

{
  short sVar1;
  
  if ((((b->flags & BTN_DIMMED) == 0) && ((b->flags & BTN_HIDDEN) == 0)) &&
     (sVar1 = PtInRect(pt,&b->rect), sVar1 != 0)) {
    return 1;
  }
  return 0;
}


// ===== TrackButton @ 00027a60

/* Inverts b while the mouse is held on it; 1 if released inside.
   [source: strbtn.c]
   ---- analysis note:
   Named: inverts the button while the mouse button is held, returns 1 if released inside */

short TrackButton(Button *b,Point pt)

{
  short sVar1;
  bool bVar2;
  
  InvertRect(&b->rect);
  bVar2 = true;
  while (sVar1 = WaitMouseUp(), sVar1 != 0) {
    AnimateScenes();
    GetMouse(&pt);
    sVar1 = PtInRect(pt,&b->rect);
    if (sVar1 != bVar2) {
      InvertRect(&b->rect);
      bVar2 = bVar2 == false;
    }
  }
  if (bVar2 != false) {
    InvertRect(&b->rect);
  }
  return (int)bVar2;
}


// ===== GetButtonList @ 00027adc

/* Named: returns the current button array/count (0x37e70/0x37b74) */

short GetButtonList(Button **list)

{
  *list = gButtonList;
  return gButtonCount;
}


// ===== SetButtonList @ 00027af4

/* Named: sets the current button array and count */

void SetButtonList(Button *list,short count)

{
  gButtonCount = count;
  gButtonList = list;
  return;
}


// ===== ClearButtonList @ 00027b0c

/* Named: sets the button count to 0 */

void ClearButtonList(void)

{
  gButtonCount = 0;
  return;
}


// ===== DrawButtonList @ 00027b1a

/* Draws every button of gButtonList (DrawButton).
   Named: draws all buttons of the current list */

void DrawButtonList(void)

{
  short sVar1;
  Button *b;
  
  b = gButtonList;
  sVar1 = gButtonCount;
  while (sVar1 != 0) {
    DrawButton(b);
    b = b + 1;
    sVar1 = sVar1 + -1;
  }
  return;
}


// ===== FindAndTrackButton @ 00027b50

/* The id of the button clicked at pt and released inside, else NO_BUTTON.
   [source: strbtn.c]
   ---- analysis note:
   For the first visible, enabled button of gButtonList under pt (ButtonHit): TrackButton; returns
   its id when released inside, else -1.
   Named: finds the button under the point, tracks it and returns its id (+8) or -1 */

short FindAndTrackButton(Point pt)

{
  short sVar1;
  short sVar2;
  Button *b;
  
  b = gButtonList;
  sVar2 = gButtonCount;
  while( true ) {
    if (sVar2 == 0) {
      return -1;
    }
    sVar1 = ButtonHit(b,pt);
    if (sVar1 != 0) break;
    b = b + 1;
    sVar2 = sVar2 + -1;
  }
  sVar2 = TrackButton(b,pt);
  if (sVar2 == 0) {
    return -1;
  }
  return b->id;
}


// ===== InitEventQueue @ 00027ba6

/* Links the 20 queue elements into a ring.
   [source: event.c]
   ---- analysis note:
   Named: links the 19 free event records into a ring at 0x37e74 */

void InitEventQueue(void)

{
  int i;
  
  for (i = 0; i < 0x13; i = i + 1) {
    gEventQueue[i].qLink = gEventQueue + (i + 1);
  }
  gEventQueue[0x13].qLink = gEventQueue;
  return;
}


// ===== FlushEvents @ 00027be6

/* Empties the queue.
   [source: event.c]
   ---- analysis note:
   Named: empties the event queue (head = tail) */

void FlushEvents(void)

{
  gEventQHead = gEventQTail;
  return;
}


// ===== PostEvent @ 00027bf8

/* Appends an event with the current mouse position, modifiers and time,
   if its type is enabled in gSysEvtMask.  A full queue loses its oldest event.
   [source: event.c]
   ---- analysis note:
   Named: appends {what, message, mouse x/y, modifiers 0x381c6, VBL time} if the type is enabled in
   mask 0x37ba6 */

void PostEvent(short eventNum,long eventMsg)

{
  ulong uVar1;
  EventQElem *pEVar2;
  
  pEVar2 = gEventQTail;
  if ((gSysEvtMask & 1 << (eventNum & 0x3fU)) != 0) {
    if (gEventQTail->qLink == gEventQHead) {
      gEventQHead = gEventQHead->qLink;
    }
    (gEventQTail->event).what = eventNum;
    (pEVar2->event).message = eventMsg;
    (pEVar2->event).where.h = gMousePos.h;
    (pEVar2->event).where.v = gMousePos.v;
    (pEVar2->event).modifiers = gModifiers;
    uVar1 = gVblCount;
    (pEVar2->event).when = uVar1;
    gEventQTail = gEventQTail->qLink;
  }
  return;
}


// ===== GetOSEvent @ 00027c70

/* Removes the next event from the queue and returns 1; with an empty queue
   it returns 0 and a null event holding the mouse position and time.
   [source: event.c]
   ---- analysis note:
   Named: dequeues the next event, or builds a null event with mouse position/time */

short GetOSEvent(EventRecord *theEvent)

{
  ulong uVar1;
  EventQElem *pEVar2;
  long lVar3;
  short hasEvent;
  
  pEVar2 = gEventQHead;
  if (gEventQHead == gEventQTail) {
    if (gGemdosKeyPoll != 0) {
      lVar3 = Cconis();
      if (lVar3 != 0) {
        Cnecin();
      }
    }
    theEvent->what = NULL_EVENT;
    (theEvent->where).h = gMousePos.h;
    (theEvent->where).v = gMousePos.v;
    theEvent->modifiers = gModifiers;
    uVar1 = gVblCount;
    theEvent->when = uVar1;
    hasEvent = 0;
  }
  else {
    *(undefined4 *)&(theEvent->where).v = *(undefined4 *)&(gEventQHead->event).where.v;
    *(undefined4 *)((long)&theEvent->when + 2) = *(undefined4 *)((long)&(pEVar2->event).when + 2);
    *(undefined4 *)((long)&theEvent->message + 2) =
         *(undefined4 *)((long)&(pEVar2->event).message + 2);
    *(undefined4 *)theEvent = *(undefined4 *)&pEVar2->event;
    gEventQHead = gEventQHead->qLink;
    hasEvent = 1;
  }
  return hasEvent;
}


// ===== GetNextEvent @ 00027cf4

/* Removes events until one matches eventMask; 0 if the queue runs dry.
   [source: event.c]
   ---- analysis note:
   Named: dequeues events until one matches the mask */

short GetNextEvent(short eventMask,EventRecord *theEvent)

{
  short hasEvent;
  
  do {
    hasEvent = GetOSEvent(theEvent);
    if (hasEvent == 0) {
      return 0;
    }
  } while ((eventMask & 1 << (theEvent->what & 0x3f)) == 0);
  return hasEvent;
}


// ===== EventAvail @ 00027d22

/* Copies the first event matching eventMask without removing it.
   [source: event.c]
   ---- analysis note:
   Named: peeks for a matching event without removing it */

short EventAvail(short eventMask,EventRecord *theEvent)

{
  EventQElem *pEVar1;
  bool bVar2;
  
  pEVar1 = gEventQHead;
  while ((pEVar1 != gEventQTail && ((eventMask & 1 << ((pEVar1->event).what & 0x3f)) == 0))) {
    pEVar1 = pEVar1->qLink;
  }
  bVar2 = pEVar1 != gEventQTail;
  if (bVar2) {
    *(undefined4 *)&(theEvent->where).v = *(undefined4 *)&(pEVar1->event).where.v;
    *(undefined4 *)((long)&theEvent->when + 2) = *(undefined4 *)((long)&(pEVar1->event).when + 2);
    *(undefined4 *)((long)&theEvent->message + 2) =
         *(undefined4 *)((long)&(pEVar1->event).message + 2);
    *(undefined4 *)theEvent = *(undefined4 *)&pEVar1->event;
  }
  return (short)bVar2;
}


// ===== Button @ 00027d72

/* Non-zero while the left mouse button is down.
   [source: event.c]
   ---- analysis note:
   gMouseButtons & 2: left button down (non-zero).
   Named: returns mouse-button-down state (0x38204 & 2) */

short Button(void)

{
  return gMouseButtons & 2;
}


// ===== GetMouse @ 00027d84

/* The mouse position in the current port's local coordinates.
   [source: event.c]
   ---- analysis note:
   Named: returns the mouse position in local coordinates (minus origin 0x3a074/76) */

void GetMouse(Point *mouseLoc)

{
  mouseLoc->h = gOriginH + gMousePos.h;
  mouseLoc->v = gOriginV + gMousePos.v;
  return;
}


// ===== StillDown @ 00027db2

/* 1 while the button is down and no mouse-up is queued.
   [source: event.c]
   ---- analysis note:
   1 while the left button is down and no mouseUp is queued (no callers).
   Named: true while the button is down and no mouse-up event is queued */

short StillDown(void)

{
  EventQElem *pEVar1;
  short sVar2;
  EventQElem *pEVar3;
  
  pEVar1 = gEventQTail;
  pEVar3 = gEventQHead;
  sVar2 = Button();
  if (sVar2 != 0) {
    for (; (pEVar3 != pEVar1 && ((pEVar3->event).what != MOUSE_UP)); pEVar3 = pEVar3->qLink) {
    }
    if (pEVar3 == pEVar1) {
      return 1;
    }
  }
  return 0;
}


// ===== WaitMouseUp @ 00027df2

/* Consumes a queued mouse-up (and every event before it) and returns 0;
   otherwise returns Button().
   [source: event.c]
   ---- analysis note:
   Removes a queued mouseUp and returns 0; otherwise returns Button().
   Named: consumes a queued mouse-up event; returns whether the button is still down */

short WaitMouseUp(void)

{
  EventQElem *pEVar1;
  short sVar2;
  EventQElem *pEVar3;
  
  pEVar1 = gEventQTail;
  pEVar3 = gEventQHead;
  sVar2 = Button();
  for (; (pEVar3 != pEVar1 && ((pEVar3->event).what != MOUSE_UP)); pEVar3 = pEVar3->qLink) {
  }
  if (pEVar3 != pEVar1) {
    gEventQHead = pEVar3->qLink;
    sVar2 = 0;
  }
  return sVar2;
}


// ===== OpenPort @ 00027e36

/* Initialises port on the whole screen and makes it the current port.
   [source: qdraw.c]
   ---- analysis note:
   Named: initialises a graf port on the screen bitmap 0x3d79c, makes it current, fg 9 / bg 6 */

void OpenPort(GrafPort *port)

{
  short sVar1;
  short sVar2;
  
  (port->portBits).bounds.bottom = gScreenBits.bounds.bottom;
  sVar2 = gScreenBits.bounds.right;
  (port->portBits).bounds.top = gScreenBits.bounds.top;
  sVar1 = gScreenBits.bounds.left;
  (port->portBits).bounds.right = sVar2;
  (port->portBits).rowBytes = gScreenBits.rowBytes;
  (port->portBits).bounds.left = sVar1;
  (port->portBits).baseAddr = gScreenBits.baseAddr;
  sVar2 = gScreenBits.bounds.bottom;
  (port->portRect).right = gScreenBits.bounds.right;
  sVar1 = gScreenBits.bounds.top;
  (port->portRect).bottom = sVar2;
  (port->portRect).left = gScreenBits.bounds.left;
  (port->portRect).top = sVar1;
  gThePort = port;
  port->fgColor = COLOR_TEXT;
  gThePort->bkColor = COLOR_BACKGROUND;
  return;
}


// ===== ClosePort @ 00027e86

/* Nothing to release.
   [source: qdraw.c]
   ---- analysis note:
   Empty (paired with OpenPort). */

void ClosePort(void)

{
  return;
}


// ===== SetPortBits @ 00027e8e

/* Retargets the current port to the bitmap bm.
   [source: qdraw.c]
   ---- analysis note:
   Named: copies a 14-byte bitmap descriptor into the current port */

void SetPortBits(BitMap *bm)

{
  short sVar1;
  GrafPort *pGVar2;
  
  pGVar2 = gThePort;
  (gThePort->portBits).bounds.bottom = (bm->bounds).bottom;
  sVar1 = (bm->bounds).right;
  (pGVar2->portBits).bounds.top = (bm->bounds).top;
  (pGVar2->portBits).bounds.right = sVar1;
  sVar1 = (bm->bounds).left;
  (pGVar2->portBits).rowBytes = bm->rowBytes;
  (pGVar2->portBits).bounds.left = sVar1;
  (pGVar2->portBits).baseAddr = bm->baseAddr;
  return;
}


// ===== FillRectColor @ 00027eb0

/* Fills r with colour, keeping the port's foreground colour.
   [source: qdraw.c]
   ---- analysis note:
   Fills r (local coordinates) with colour on gThePort: swaps fgColor around FillRectLow. */

void FillRectColor(Rect *r,ColorIndex colour)

{
  ColorIndex CVar1;
  short sVar2;
  short sVar3;
  
  sVar3 = gOriginV;
  sVar2 = gOriginH;
  CVar1 = gThePort->fgColor;
  gThePort->fgColor = colour;
  FillRectLow(gThePort,r->left - sVar2,r->top - sVar3,r->right - sVar2,r->bottom - sVar3);
  gThePort->fgColor = CVar1;
  return;
}


// ===== FrameRect @ 00027f22

/* Outlines r in the foreground colour, keeping the pen.  Unlike the Mac,
   the right and bottom edges are part of the frame.
   [source: qdraw.c]
   ---- analysis note:
   Outlines r (local coordinates) in gThePort->fgColor with MoveTo/LineTo, keeping the pen; right
   and bottom edges included (unlike the Mac). */

void FrameRect(Rect *r)

{
  Point PVar1;
  
  PVar1 = gThePort->pnLoc;
  MoveTo(r->left,r->top);
  LineTo(r->right,r->top);
  LineTo(r->right,r->bottom);
  LineTo(r->left,r->bottom);
  LineTo(r->left,r->top);
  gThePort->pnLoc = PVar1;
  return;
}


// ===== InvertRect @ 00027f94

/* XOR-inverts r.
   [source: qdraw.c]
   ---- analysis note:
   XOR-inverts r (local coordinates) on gThePort via InvertRectLow. */

void InvertRect(Rect *r)

{
  InvertRectLow(gThePort,r->left - gOriginH,r->top - gOriginV,r->right - gOriginH,
                r->bottom - gOriginV);
  return;
}


// ===== RecolorRect @ 00027fe2

/* Inside r, pixels of colour from become colour to.
   [source: qdraw.c]
   ---- analysis note:
   Pixels of colour from become colour to inside r (ReplaceColorInRect, global coordinates). */

void RecolorRect(Rect *r,short from,short to)

{
  ReplaceColorInRect(gThePort,r->left - gOriginH,r->top - gOriginV,r->right - gOriginH,
                     r->bottom - gOriginV,from,to);
  return;
}


// ===== InsetRect @ 00028038

/* Shrinks r by dh at the left and right and by dv at the top and bottom.
   [source: qdraw.c]
   ---- analysis note:
   Shrinks r by dh on the left and right and dv on the top and bottom (negative values grow it). */

void InsetRect(Rect *r,short dh,short dv)

{
  r->left = dh + r->left;
  r->top = dv + r->top;
  r->right = r->right - dh;
  r->bottom = r->bottom - dv;
  return;
}


// ===== UnionRect @ 00028066

/* dst = the bounding rectangle of a and b.
   [source: qdraw.c]
   ---- analysis note:
   dst = bounding rectangle of a and b. */

void UnionRect(Rect *a,Rect *b,Rect *dst)

{
  short sVar1;
  
  if (a->top < b->top) {
    sVar1 = a->top;
  }
  else {
    sVar1 = b->top;
  }
  dst->top = sVar1;
  if (a->left < b->left) {
    sVar1 = a->left;
  }
  else {
    sVar1 = b->left;
  }
  dst->left = sVar1;
  if (b->right < a->right) {
    sVar1 = a->right;
  }
  else {
    sVar1 = b->right;
  }
  dst->right = sVar1;
  if (b->bottom < a->bottom) {
    sVar1 = a->bottom;
  }
  else {
    sVar1 = b->bottom;
  }
  dst->bottom = sVar1;
  return;
}


// ===== PtInRect @ 000280d8

/* 1 if pt lies in r, all four edges included.
   [source: qdraw.c]
   ---- analysis note:
   1 if pt lies in r (all four edges inclusive), else 0.
   Named: 1 if (x,y) lies inside the rect */

short PtInRect(Point pt,Rect *r)

{
  short sVar1;
  
  if ((((pt.h < r->left) || (r->right < pt.h)) || (pt.v < r->top)) || (r->bottom < pt.v)) {
    sVar1 = 0;
  }
  else {
    sVar1 = 1;
  }
  return sVar1;
}


// ===== SetOrigin @ 00028114

/* Makes (h, v) the local coordinates of the screen's top-left corner.
   [source: qdraw.c]
   ---- analysis note:
   Makes (h, v) the local coordinate of the screen's top-left (gOriginH/V), as on the Mac;
   SetOrigin(-r.left, -r.top) puts local (0, 0) at the corner of r. One origin for all ports. */

void SetOrigin(short h,short v)

{
  gOriginH = h;
  gOriginV = v;
  return;
}


// ===== LocalToGlobal @ 0002812c

/* Local to screen coordinates.
   [source: qdraw.c]
   ---- analysis note:
   Converts *pt from local to screen coordinates (adds gOriginH / gOriginV).
   Named: adds the origin to a point */

void LocalToGlobal(Point *pt)

{
  pt->h = gOriginH + pt->h;
  pt->v = gOriginV + pt->v;
  return;
}


// ===== GlobalToLocal @ 0002814e

/* Screen to local coordinates.
   [source: qdraw.c]
   ---- analysis note:
   Converts *pt from screen to local coordinates (subtracts gOriginH / gOriginV).
   Named: subtracts the origin from a point */

void GlobalToLocal(Point *pt)

{
  pt->h = pt->h - gOriginH;
  pt->v = pt->v - gOriginV;
  return;
}


// ===== SetPt @ 00028170

/* pt->h = h, pt->v = v. */

void SetPt(Point *pt,short h,short v)

{
  pt->h = h;
  pt->v = v;
  return;
}


// ===== SubPt @ 0002818a

/* dst -= src
   [source: qdraw.c]
   ---- analysis note:
   *dst -= src (Mac SubPt). */

void SubPt(Point src,Point *dst)

{
  dst->h = dst->h - src.h;
  dst->v = dst->v - src.v;
  return;
}


// ===== MoveTo @ 000281a8

/* Moves the pen to (h, v).
   [source: qdraw.c]
   ---- analysis note:
   Sets the pen of gThePort to local (h, v): pnLoc = (h - gOriginH, v - gOriginV). */

void MoveTo(short h,short v)

{
  (gThePort->pnLoc).h = h - gOriginH;
  (gThePort->pnLoc).v = v - gOriginV;
  return;
}


// ===== LineTo @ 000281d8

/* Draws a line from the pen to (h, v); the pen moves there.
   [source: qdraw.c]
   ---- analysis note:
   Draws a line from the pen to local (h, v) on gThePort (DrawLineLow) and moves the pen there. */

void LineTo(short h,short v)

{
  DrawLineLow(gThePort,h - gOriginH,v - gOriginV);
  return;
}


// ===== Line @ 00028206

/* Draws a line from the pen by (dh, dv).
   [source: qdraw.c]
   ---- analysis note:
   Draws a line from the pen by (dh, dv) (DrawLineLow, global coordinates). */

void Line(short dh,short dv)

{
  DrawLineLow(gThePort,((gThePort->pnLoc).h + dh) - gOriginH,((gThePort->pnLoc).v + dv) - gOriginV);
  return;
}


// ===== SysBeep @ 00028248

/* Rings the console bell.
   [source: qdraw.c]
   ---- analysis note:
   Named: Bconout(2,7) bell */

void SysBeep(void)

{
  Bconout(2,7);
  return;
}


// ===== QuitGame @ 00028260

/* Leaves the game: exit(0).
   [source: toolutil.c]
   ---- analysis note:
   Named: exit(0) */

void QuitGame(void)

{
  exit(0);
  return;
}


// ===== Munger @ 00028272

/* Mac Munger: searches the handle's data from offset for the len1 bytes at
   ptr1 (ptr1 == 0: take len1 bytes at offset; len1 < 0: up to the end),
   then replaces them with the len2 bytes at ptr2, resizing the handle.
   Returns the offset after the inserted bytes, or the offset of the match
   when ptr2 is 0, or -1 when the pattern is not found.
   
   BUG (latent): after a partial match the search does not advance, so the
   same position matches again and the loop never ends.
   [source: toolutil.c]
   ---- analysis note:
   Named: Mac-style Munger: search a pattern in a handle and replace/insert bytes (resizes the
   handle)
   BUG (latent): after a partial match the search does not advance: on a mismatch 0x28310-0x2831E
   branches back to 0x282BE with A3 unchanged, the first byte matches again and the compare repeats
   for ever. Only caller ExpandFormatArgs: a format with an unknown %x (skipped by the default case
   0x271D4) followed by a known conversion hangs. */

long Munger(Handle h,long offset,void *ptr1,long len1,void *ptr2,long len2)

{
  char *pcVar1;
  long newSize;
  Size SVar2;
  long lVar3;
  int iVar4;
  char *pcVar5;
  char *pcVar6;
  char *pcVar7;
  
  SVar2 = GetHandleSize(h);
  pcVar5 = *h + offset;
  pcVar1 = *h + SVar2;
  if (ptr1 == (void *)0x0) {
    if (len1 < 0) {
      len1 = SVar2 - offset;
    }
  }
  else {
    do {
      for (; (*pcVar5 != *(char *)ptr1 && (pcVar5 < pcVar1)); pcVar5 = pcVar5 + 1) {
      }
      if (pcVar1 <= pcVar5) {
        return -1;
      }
      iVar4 = 0;
      pcVar7 = ptr1;
      for (pcVar6 = pcVar5; ((*pcVar6 == *pcVar7 && (iVar4 < len1)) && (pcVar6 < pcVar1));
          pcVar6 = pcVar6 + 1) {
        pcVar7 = pcVar7 + 1;
        iVar4 = iVar4 + 1;
      }
    } while ((iVar4 < len1) && (pcVar6 < pcVar1));
  }
  lVar3 = (long)((int)pcVar5 - (int)*h);
  if (ptr2 != (void *)0x0) {
    newSize = len2 + (SVar2 - len1);
    if (SVar2 < newSize) {
      SetHandleSize(h,newSize);
    }
    BlockMove(*h + lVar3 + len1,*h + lVar3 + len2,(Size)(*h + (SVar2 - (long)(*h + lVar3 + len1))));
    BlockMove(ptr2,*h + lVar3,len2);
    if (newSize < SVar2) {
      SetHandleSize(h,newSize);
    }
    lVar3 = len2 + lVar3;
  }
  return lVar3;
}


// ===== BlockMove @ 000283d4

/* Mac BlockMove(src, dst, count), overlap-safe (memmove). The addresses are
   masked to 24 bits. When dst lies inside (src, src + count) it copies
   backwards. Long words when src and dst are both even, bytes otherwise and
   for the rest.
   [source: toolutil.c]
   ---- analysis note:
   Memory Manager BlockMove(src, dst, count), overlap-safe (memmove). Addresses are masked to 24
   bits.
   If dst lies inside (src, src + count) it copies backwards, else forwards. Long words when src and
   dst are
   both even (backwards: the count & 3 odd bytes first), single bytes otherwise and for the rest. */

void BlockMove(void *srcPtr,void *destPtr,Size byteCount)

{
  bool bVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  
  if ((((ulong)srcPtr & 1) == 0) && (((ulong)destPtr & 1) == 0)) {
    bVar1 = true;
  }
  else {
    bVar1 = false;
  }
  puVar3 = (undefined4 *)((ulong)srcPtr & 0xffffff);
  puVar2 = (undefined4 *)((ulong)destPtr & 0xffffff);
  if ((puVar3 < puVar2) && (puVar2 < (undefined4 *)((long)puVar3 + byteCount))) {
    puVar3 = (undefined4 *)(byteCount + (long)puVar3);
    puVar2 = (undefined4 *)(byteCount + (long)puVar2);
    if (bVar1) {
      for (; (byteCount & 3U) != 0; byteCount = byteCount - 1) {
        puVar3 = (undefined4 *)((long)puVar3 + -1);
        puVar2 = (undefined4 *)((long)puVar2 + -1);
        *(undefined1 *)puVar2 = *(undefined1 *)puVar3;
      }
      for (; 3 < (ulong)byteCount; byteCount = byteCount - 4) {
        puVar3 = puVar3 + -1;
        puVar2 = puVar2 + -1;
        *puVar2 = *puVar3;
      }
    }
    while (byteCount != 0) {
      puVar3 = (undefined4 *)((long)puVar3 + -1);
      puVar2 = (undefined4 *)((long)puVar2 + -1);
      *(undefined1 *)puVar2 = *(undefined1 *)puVar3;
      byteCount = byteCount - 1;
    }
  }
  else {
    if (bVar1) {
      for (; 3 < (ulong)byteCount; byteCount = byteCount - 4) {
        *puVar2 = *puVar3;
        puVar2 = puVar2 + 1;
        puVar3 = puVar3 + 1;
      }
    }
    while (byteCount != 0) {
      *(undefined1 *)puVar2 = *(undefined1 *)puVar3;
      byteCount = byteCount - 1;
      puVar2 = (undefined4 *)((long)puVar2 + 1);
      puVar3 = (undefined4 *)((long)puVar3 + 1);
    }
  }
  return;
}


// ===== NumToString @ 00028482

/* Decimal ASCII of n into s, with a '-' sign. Five digits at most: only
   correct for |n| < 100000.
   [source: toolutil.c]
   ---- analysis note:
   Decimal ASCII of n with a '-' sign, using gPowersOf10 (5 digits: correct only for |n| < 100000).
    */

void NumToString(long n,char *s)

{
  long lVar1;
  int iVar2;
  char *pcVar3;
  char *pcVar4;
  
  if (n == 0) {
    pcVar3 = s + 1;
    *s = '0';
  }
  else {
    pcVar4 = s;
    if (n < 0) {
      pcVar4 = s + 1;
      *s = '-';
      n = lrmul(n,-1);
    }
    iVar2 = 5;
    while (n < gPowersOf10[iVar2]) {
      iVar2 = iVar2 + -1;
    }
    do {
      lVar1 = lrdiv(n,(long)gPowersOf10[iVar2]);
      pcVar3 = pcVar4 + 1;
      *pcVar4 = (char)lVar1 + '0';
      n = lrrem(n,(long)gPowersOf10[iVar2]);
      iVar2 = iVar2 + -1;
      pcVar4 = pcVar3;
    } while (iVar2 != 0);
  }
  *pcVar3 = '\0';
  return;
}


// ===== ReopenResFile @ 00028528

/* Re-opens a resource file that CloseResFileHandles closed: asks for its
   disk (A or B), opens it and keeps the GEMDOS handle in map->fileRef (-1 if
   that fails).  Returns whether the file is open; the callers ignore it.
   [source: reopen.c]
   ---- analysis note:
   Re-opens a closed resource file after a disk swap: asks for disk A or B (map->fileIndex & 1,
   OpenResFileWithDiskPrompt), opens gResFileNames[...] and stores the GEMDOS handle in map->fileRef
   (-1 if it fails). Callers ignore any result. */

void ReopenResFile(ResMap *map)

{
  uint fileIndex;
  int iVar1;
  
  fileIndex = map->fileIndex & 1;
  OpenResFileWithDiskPrompt(fileIndex);
  iVar1 = open(gResFileNames[(int)fileIndex],OPEN_READ);
  map->fileRef = iVar1;
  return;
}


// ===== trampoline_to_diskcheck @ 0002857c

/* Not a real function: a lone BRA.W 0x2869C. OpenResFile's self-patched word at
   0x28682 (0xAF7D + CRC 0xB083 = 0x6000, BRA.W) jumps here, and from here back into OpenResFile's
   disk-check
   path: DiskProtectionCheck / key-disk prompt, DecryptOpenResFile(key), wipe, backup-disk prompt,
   check B, open
   and map read. The decompile follows that code and reads OpenResFile's frame through A6
   (unaff_A6). */

ulong trampoline_to_diskcheck(void)

{
  undefined2 extraout_D0u;
  uint extraout_D0u_00;
  long lVar1;
  short sVar3;
  int iVar4;
  ResMap *map;
  ulong uVar2;
  uint uVar5;
  code *pcVar6;
  code *pcVar7;
  ResRefEntry *ref;
  ResTypeEntry *pRVar8;
  long unaff_A6;
  
  while( true ) {
    VerifyLoaderVectors_A();
    lVar1 = DiskProtectionCheck();
    if (0 < lVar1) break;
    gKeyDiskRetried = 1;
    PromptInsertDisk(gKeyDiskPrompt,gKeyDiskPromptArgs[0]);
  }
  DecryptOpenResFile((short)lVar1);
  pcVar7 = DecryptOpenResFile;
  do {
    pcVar6 = pcVar7 + 2;
    *(undefined2 *)pcVar7 = 0;
    pcVar7 = pcVar6;
  } while (pcVar6 < (code *)0x2877c);
  sVar3 = IsFloppyMode();
  if ((sVar3 != 0) && (gKeyDiskRetried != 0)) {
    do {
      PromptInsertDisk(gBackupDiskPrompt,gKeyDiskPromptArgs[0]);
      lVar1 = DiskProtectionCheck();
    } while (0 < lVar1);
  }
  pcVar7 = DiskProtectionCheck;
  do {
    pcVar6 = pcVar7 + 2;
    *(undefined2 *)pcVar7 = 0x4ed0;
    pcVar7 = pcVar6;
  } while (pcVar6 < (code *)0x1f516);
  ClearTraceVector();
  VerifyLoaderVectors_B();
  OpenResFileWithDiskPrompt(*(short *)(unaff_A6 + 8));
  iVar4 = open(gResFileNames[*(int *)(unaff_A6 + 8)],OPEN_READ);
  uVar2 = CONCAT31((int3)(CONCAT22(extraout_D0u,iVar4) >> 8),(char)iVar4);
  if ((int)uVar2 != -1) {
    PurgeResources();
    read(iVar4,(char *)(unaff_A6 + -0x10),0x10);
    map = (ResMap *)NewPtr(*(Size *)(unaff_A6 + -4));
    if (map != (ResMap *)0x0) {
      lseek(iVar4,*(long *)(unaff_A6 + -0xc),SEEK_START);
      read(iVar4,(char *)map,*(int *)(unaff_A6 + -2));
      map->next = gResFileList;
      gResFileList = map;
      (map->header).dataOffset = *(long *)(unaff_A6 + -0x10);
      (map->header).mapOffset = *(long *)(unaff_A6 + -0xc);
      (map->header).dataLength = *(long *)(unaff_A6 + -8);
      (map->header).mapLength = *(long *)(unaff_A6 + -4);
      map->fileRef = iVar4;
      map->fileIndex = *(short *)(unaff_A6 + 8);
      pRVar8 = map->types;
      for (uVar5 = 0; uVar5 <= (uint)map->numTypesMinus1; uVar5 = uVar5 + 1) {
        ref = (ResRefEntry *)((long)map->types + ((ulong)(uint)pRVar8->refListOffset - 2));
        for (iVar4 = 0; iVar4 <= pRVar8->countMinus1; iVar4 = iVar4 + 1) {
          if ((ref->attributes & resPreload) != resNone) {
            if ((*(int *)(unaff_A6 + 8) == 0) && (sVar3 = IsSoundPlaying(), sVar3 == 0)) {
              *(undefined2 *)(unaff_A6 + 8) = 0xffff;
              PlaySelectedSound(TUNE_GROUP_HONOURS,1);
            }
            LoadPreloadResource(ref,map);
          }
          ref = ref + 1;
        }
        pRVar8 = pRVar8 + 1;
      }
      return 1;
    }
    close(iVar4);
    uVar2 = (ulong)extraout_D0u_00 << 0x10;
  }
  return uVar2 & 0xffff0000;
}


// ===== CloseResFileHandles @ 00028580

/* On floppies, closes every open resource file and marks it closed (-1):
   ReopenResFile opens it again, with a disk prompt, when a resource is next
   read from it.  On a hard disk the files stay open.
   
   Hand edit (tools/handedits.py): the original tests the handle with
   `tst 20(a5); nop; ble`, in the bytes of the `cmpi $1, 20(a5); blt` that
   `fileRef >= 1` compiles to.  No C form gives that tst.
   [source: closeres.c]
   ---- analysis note:
   If gDriveMode < 2 (floppies): close every open resource file and set its fileRef to -1;
   ReopenResFile reopens it (with a disk prompt) when a resource is next loaded. On a hard disk the
   files stay open. */

void CloseResFileHandles(void)

{
  ResMap *pRVar1;
  
  pRVar1 = gResFileList;
  if ((int)gDriveMode < 2) {
    for (; pRVar1 != (ResMap *)0x0; pRVar1 = pRVar1->next) {
      if (0 < pRVar1->fileRef) {
        close(pRVar1->fileRef);
        pRVar1->fileRef = -1;
      }
    }
  }
  return;
}


// ===== OpenResFile @ 000285c6

/* short OpenResFile(short fileIndex): open APIRATES.REZ (0) or BPIRATES.REZ (1) from gResFileNames.
   Reads the 16-byte resource header, allocates mapLength, reads the map (only the low 16 bits of
   mapLength, 0x288B6, sign-extended by read), fills the map's
   header copy / next / fileRef / fileIndex, pushes it on gResFileList, then loads every
   resource with the resPreload attribute (0x04). Returns 1, or 0 on error.
   First call (fileIndex 0): code-CRC self-patch at 0x28682, vector check A, track-79 disk
   check, DecryptOpenResFile(key), wipe, backup-disk prompt, check B. The bytes marked
   'decrypted' were patched into this database by DecryptOpenResFile.java; on disk they are
   encrypted (stored value in each EOL comment).
   Without the copy protection the rebuild replaces it with a plain C version
   (source/dat/src/openres.c). */

short OpenResFile(short fileIndex)

{
  ushort uVar1;
  long checkResult;
  short fd;
  int iVar2;
  ResMap *map;
  uint typeIdx;
  code *pcVar3;
  code *pcVar4;
  ResRefEntry *refEntry;
  ResTypeEntry *type;
  ResHeader hdr;
  
  if ((char)fileIndex == '\0') {
                    /* CRC16(0x1f37a, 275 words, init 0xFFFF, poly 0x8005) = 0xB083 is added to the
                       word at 0x28682. */
    uVar1 = CRC16_Words((ushort *)DiskProtectionCheck,protect_code_words,0xffff,0x8005);
    iRam00028682 = uVar1 + iRam00028682;
                    /* Self-patched: 0xAF7D + 0xB083 = 0x6000 -> BRA.W 0x2857c -> BRA.W 0x2869c.
                       Tampered protection code leaves a Line-A opcode here instead.
                       SMC target: 0xAF7D + 0xB083 = 0x6000 (by 0x28670) */
    while( true ) {
      VerifyLoaderVectors_A();
      checkResult = DiskProtectionCheck();
                    /* Real return point. Result <= 0 -> prompt for the key disk and retry; else D6
                       = key. */
      if (0 < checkResult) break;
      gKeyDiskRetried = 1;
      PromptInsertDisk(gKeyDiskPrompt,gKeyDiskPromptArgs[0]);
    }
    DecryptOpenResFile((short)checkResult);
    pcVar4 = DecryptOpenResFile;
    do {
      pcVar3 = pcVar4 + 2;
      *(undefined2 *)pcVar4 = 0;
      pcVar4 = pcVar3;
    } while (pcVar3 < (code *)0x2877c);
    fd = IsFloppyMode();
    if ((fd != 0) && (gKeyDiskRetried != 0)) {
      do {
        PromptInsertDisk(gBackupDiskPrompt,gKeyDiskPromptArgs[0]);
        checkResult = DiskProtectionCheck();
      } while (0 < checkResult);
    }
    pcVar4 = DiskProtectionCheck;
    do {
      pcVar3 = pcVar4 + 2;
      *(undefined2 *)pcVar4 = 0x4ed0;
      pcVar4 = pcVar3;
    } while (pcVar3 < (code *)0x1f516);
    ClearTraceVector();
  }
  VerifyLoaderVectors_B();
  OpenResFileWithDiskPrompt(fileIndex);
  iVar2 = open(gResFileNames[fileIndex],OPEN_READ);
  if (iVar2 != -1) {
    PurgeResources();
    read(iVar2,(char *)&hdr,0x10);
    map = (ResMap *)NewPtr(hdr.mapLength);
    if (map != (ResMap *)0x0) {
      lseek(iVar2,hdr.mapOffset,SEEK_START);
      read(iVar2,(char *)map,hdr.mapLength._2_2_);
      map->next = gResFileList;
      gResFileList = map;
      (map->header).dataOffset = hdr.dataOffset;
      (map->header).mapOffset = hdr.mapOffset;
      (map->header).dataLength = hdr.dataLength;
      (map->header).mapLength = hdr.mapLength;
      map->fileRef = iVar2;
      map->fileIndex = fileIndex;
      type = map->types;
      for (typeIdx = 0; typeIdx <= (uint)map->numTypesMinus1; typeIdx = typeIdx + 1) {
        refEntry = (ResRefEntry *)((long)map->types + ((ulong)(uint)type->refListOffset - 2));
        for (iVar2 = 0; iVar2 <= type->countMinus1; iVar2 = iVar2 + 1) {
          if ((refEntry->attributes & resPreload) != resNone) {
            if ((fileIndex == 0) && (fd = IsSoundPlaying(), fd == 0)) {
              fileIndex = -1;
              PlaySelectedSound(TUNE_GROUP_HONOURS,1);
            }
            LoadPreloadResource(refEntry,map);
          }
          refEntry = refEntry + 1;
        }
        type = type + 1;
      }
      return 1;
    }
    close(iVar2);
  }
  return 0;
}


// ===== DecryptOpenResFile @ 000286e8

/* key passed in D6 (disk-check result) */

void DecryptOpenResFile(short key)

{
  int *piVar1;
  int *piVar2;
  
                    /* SMC target: zeroed after use by 0x287ae */
  SupexecRestOfCaller();
  iRam00028836 = iRam00028836 - key;
  iRam000288bc = iRam000288bc - key;
  piVar2 = (int *)0x28876;
  do {
    piVar1 = piVar2 + 1;
    *piVar2 = key + *piVar2;
    piVar2 = piVar1;
  } while (piVar1 < (int *)0x2887f);
  piVar2 = (int *)0x288d6;
  do {
    piVar1 = piVar2 + 1;
    *piVar2 = *piVar2 - key;
    piVar2 = piVar1;
  } while (piVar1 < (int *)0x288f7);
  return;
}


// ===== AfterDiskCheck_WipeProtection @ 000287a6

/* Retries DiskProtectionCheck, then overwrites the protection code $1F37A..$1F515 with $4ED0
   (JMP (A0)), clears the trace vector and runs VerifyLoaderVectors_B. */

ulong AfterDiskCheck_WipeProtection(void)

{
  undefined2 extraout_D0u;
  uint extraout_D0u_00;
  short sVar3;
  long lVar1;
  int iVar4;
  ResMap *map;
  ulong uVar2;
  uint uVar5;
  code *pcVar6;
  code *pcVar7;
  ResRefEntry *ref;
  ResTypeEntry *pRVar8;
  long unaff_A6;
  
                    /* Wipe the decryptor, then if the key disk was prompted for, ask for the backup
                       copy
                       of Disk A and loop until the disk check fails (key disk removed).
                       Then fill DiskProtectionCheck with $4ED0, clear the trace vector, run check
                       B. */
  pcVar7 = DecryptOpenResFile;
  do {
    pcVar6 = pcVar7 + 2;
    *(undefined2 *)pcVar7 = 0;
    pcVar7 = pcVar6;
  } while (pcVar6 < (code *)0x2877c);
  sVar3 = IsFloppyMode();
  if ((sVar3 != 0) && (gKeyDiskRetried != 0)) {
    do {
      PromptInsertDisk(gBackupDiskPrompt,gKeyDiskPromptArgs[0]);
      lVar1 = DiskProtectionCheck();
    } while (0 < lVar1);
  }
  pcVar7 = DiskProtectionCheck;
  do {
    pcVar6 = pcVar7 + 2;
    *(undefined2 *)pcVar7 = 0x4ed0;
    pcVar7 = pcVar6;
  } while (pcVar6 < (code *)0x1f516);
  ClearTraceVector();
  VerifyLoaderVectors_B();
  OpenResFileWithDiskPrompt(*(short *)(unaff_A6 + 8));
                    /* SMC target: decrypted by DecryptOpenResFile (key 0x3E0F) */
  iVar4 = open(gResFileNames[*(int *)(unaff_A6 + 8)],OPEN_READ);
  uVar2 = CONCAT31((int3)(CONCAT22(extraout_D0u,iVar4) >> 8),(char)iVar4);
  if ((int)uVar2 != -1) {
    PurgeResources();
                    /* SMC target: decrypted by DecryptOpenResFile (key 0x3E0F) */
    read(iVar4,(char *)(unaff_A6 + -0x10),0x10);
    map = (ResMap *)NewPtr(*(Size *)(unaff_A6 + -4));
    if (map != (ResMap *)0x0) {
      lseek(iVar4,*(long *)(unaff_A6 + -0xc),SEEK_START);
                    /* SMC target: decrypted by DecryptOpenResFile (key 0x3E0F) */
      read(iVar4,(char *)map,*(int *)(unaff_A6 + -2));
      map->next = gResFileList;
                    /* SMC target: decrypted by DecryptOpenResFile (key 0x3E0F) */
      gResFileList = map;
      (map->header).dataOffset = *(long *)(unaff_A6 + -0x10);
      (map->header).mapOffset = *(long *)(unaff_A6 + -0xc);
      (map->header).dataLength = *(long *)(unaff_A6 + -8);
      (map->header).mapLength = *(long *)(unaff_A6 + -4);
      map->fileRef = iVar4;
      map->fileIndex = *(short *)(unaff_A6 + 8);
      pRVar8 = map->types;
      for (uVar5 = 0; uVar5 <= (uint)map->numTypesMinus1; uVar5 = uVar5 + 1) {
        ref = (ResRefEntry *)((long)map->types + ((ulong)(uint)pRVar8->refListOffset - 2));
        for (iVar4 = 0; iVar4 <= pRVar8->countMinus1; iVar4 = iVar4 + 1) {
          if ((ref->attributes & resPreload) != resNone) {
            if ((*(int *)(unaff_A6 + 8) == 0) && (sVar3 = IsSoundPlaying(), sVar3 == 0)) {
              *(undefined2 *)(unaff_A6 + 8) = 0xffff;
              PlaySelectedSound(TUNE_GROUP_HONOURS,1);
            }
            LoadPreloadResource(ref,map);
          }
          ref = ref + 1;
        }
        pRVar8 = pRVar8 + 1;
      }
      return 1;
    }
    close(iVar4);
    uVar2 = (ulong)extraout_D0u_00 << 0x10;
  }
  return uVar2 & 0xffff0000;
}


// ===== CloseResFiles @ 00028982

/* Closes the resource files when playing from floppies.
   [source: resource.c]
   ---- analysis note:
   Closes the resource files when playing from floppies: CloseResFileHandles. */

void CloseResFiles(void)

{
  CloseResFileHandles();
  return;
}


// ===== GetResource @ 00028990

/* The resource theType / theID of the newest open file that has one, loaded
   if it was not; NULL if there is none.
   [source: resource.c]
   ---- analysis note:
   Looks theType/theID up in every open resource file (gResFileList, newest first) and returns its
   handle via LoadPreloadResource (loading it if needed); NULL if there is no such resource. */

Handle GetResource(ResType theType,short theID)

{
  Handle ppcVar1;
  int iVar2;
  uint uVar3;
  ResMap *map;
  ResRefEntry *ref;
  ResTypeEntry *pRVar4;
  
  map = gResFileList;
  do {
    if (map == (ResMap *)0x0) {
      return (Handle)0x0;
    }
    pRVar4 = map->types;
    for (uVar3 = 0; uVar3 <= (uint)map->numTypesMinus1; uVar3 = uVar3 + 1) {
      if (pRVar4->type == theType) {
        ref = (ResRefEntry *)((long)map->types + ((ulong)(uint)pRVar4->refListOffset - 2));
        for (iVar2 = 0; iVar2 <= pRVar4->countMinus1; iVar2 = iVar2 + 1) {
          if (ref->id == theID) {
            ppcVar1 = LoadPreloadResource(ref,map);
            return ppcVar1;
          }
          ref = ref + 1;
        }
      }
      pRVar4 = pRVar4 + 1;
    }
    map = map->next;
  } while( true );
}


// ===== LoadResource @ 00028a0a

/* Reads a purged resource back into its handle (ReallocHandle), the way
   LoadPreloadResource reads it.  Does nothing if the handle still holds its
   data or is not a resource.
   [source: resource.c]
   ---- analysis note:
   Re-reads a purged resource into its existing handle (ReallocHandle), the same way
   LoadPreloadResource reads it; does nothing if the handle still holds data or is not a resource.
    */

void LoadResource(Handle theResource)

{
  ulong uVar1;
  ResRefEntry *ref;
  ResMap *map;
  Size length;
  
  ref = FindResRefByHandle(theResource,&map);
  if ((ref != (ResRefEntry *)0x0) && (*ref->handle == (Ptr)0x0)) {
    if (map->fileRef == -1) {
      ReopenResFile(map);
    }
    uVar1._0_1_ = ref->attributes;
    uVar1._1_1_ = ref->dataOffset24[0];
    uVar1._2_1_ = ref->dataOffset24[1];
    uVar1._3_1_ = ref->dataOffset24[2];
    lseek(map->fileRef,(map->header).dataOffset + (uVar1 & 0xffffff),SEEK_START);
    read(map->fileRef,(char *)&length,4);
    ReallocHandle(ref->handle,length);
    if (*ref->handle != (Ptr)0x0) {
      read(map->fileRef,*ref->handle,length._2_2_);
      HSetRBit(ref->handle);
      if ((ref->attributes & resPurgeable) != resNone) {
        HPurge(ref->handle);
      }
      if ((ref->attributes & resLocked) != resNone) {
        MaybeMoveHHi(ref->handle);
        HLock(ref->handle);
      }
    }
  }
  return;
}


// ===== ReleaseResource @ 00028b06

/* Disposes a resource's handle and forgets it, so that the next GetResource
   reads it again.  A handle that is not a resource is left alone.
   [source: resource.c]
   ---- analysis note:
   Finds the resource entry holding theResource; if there is one, disposes the handle and clears
   ref->handle so the next GetResource reads it again. Non-resource handles are left alone. */

void ReleaseResource(Handle theResource)

{
  ResRefEntry *pRVar1;
  
  pRVar1 = FindResRefByHandle(theResource,(ResMap **)0x0);
  if (pRVar1 != (ResRefEntry *)0x0) {
    DisposeHandle(theResource);
    pRVar1->handle = (Handle)0x0;
  }
  return;
}


// ===== LoadPreloadResource @ 00028b36

/* ref's handle, reading the resource first if it is not loaded: re-opens
   the file if it is closed, seeks to the data, reads the 4-byte length, then
   the data into a new handle, and marks the handle purgeable or locks it as
   the attributes say.  GetResource loads every resource with it, and
   OpenResFile the preloaded ones.
   [source: resource.c]
   ---- analysis note:
   Returns ref->handle, reading the resource first if it is not loaded: reopens the file if closed,
   seeks to header.dataOffset + the 24-bit offset, reads the 4-byte length, NewHandle, reads the
   data (only the low 16 bits of the length, 0x28BA2, and MWC read sign-extends them: a low word >=
   0x8000 reads to the end of the file and overruns the handle), HSetRBit, then HPurge / MoveHHi +
   HLock per the attributes. Used by GetResource for every resource, not only preloaded ones. */

Handle LoadPreloadResource(ResRefEntry *ref,ResMap *map)

{
  ulong uVar1;
  Handle h;
  Size length;
  
  if (ref->handle == (Handle)0x0) {
    if (map->fileRef == -1) {
      ReopenResFile(map);
    }
    uVar1._0_1_ = ref->attributes;
    uVar1._1_1_ = ref->dataOffset24[0];
    uVar1._2_1_ = ref->dataOffset24[1];
    uVar1._3_1_ = ref->dataOffset24[2];
    lseek(map->fileRef,(map->header).dataOffset + (uVar1 & 0xffffff),SEEK_START);
    read(map->fileRef,(char *)&length,4);
    h = NewHandle(length);
    ref->handle = h;
    if (h != (Handle)0x0) {
      read(map->fileRef,*ref->handle,length._2_2_);
      HSetRBit(ref->handle);
      if ((ref->attributes & resPurgeable) != resNone) {
        HPurge(ref->handle);
      }
      if ((ref->attributes & resLocked) != resNone) {
        MaybeMoveHHi(ref->handle);
        HLock(ref->handle);
      }
    }
  }
  return ref->handle;
}


// ===== ReleaseResourceRef @ 00028c06

/* Disposes ref's handle, if it has one, and forgets it.
   [source: resource.c]
   ---- analysis note:
   Disposes ref->handle (if any) and clears it. */

void ReleaseResourceRef(ResRefEntry *ref)

{
  if (ref->handle != (Handle)0x0) {
    DisposeHandle(ref->handle);
    ref->handle = (Handle)0x0;
  }
  return;
}


// ===== FindResRefByHandle @ 00028c2c

/* The reference of the open file that holds h, NULL if none does.  Its map
   goes to *mapOut, unless mapOut is NULL.
   [source: resource.c]
   ---- analysis note:
   Searches every open resource file's references for the one holding h; stores its map in *mapOut
   if mapOut is not NULL. Returns the entry, or NULL. */

ResRefEntry * FindResRefByHandle(Handle h,ResMap **mapOut)

{
  int i;
  uint t;
  ResMap *map;
  ResRefEntry *ref;
  ResTypeEntry *type;
  ulong refOffset;
  
  map = gResFileList;
  do {
    if (map == (ResMap *)0x0) {
      return (ResRefEntry *)0x0;
    }
    type = map->types;
    for (t = 0; t <= (uint)map->numTypesMinus1; t = t + 1) {
      refOffset = (ulong)(uint)type->refListOffset;
      ref = (ResRefEntry *)((long)map->types + (refOffset - 2));
      for (i = 0; i <= type->countMinus1; i = i + 1) {
        if (ref->handle == h) {
          if (mapOut != (ResMap **)0x0) {
            *mapOut = map;
          }
          return ref;
        }
        ref = ref + 1;
      }
      type = type + 1;
    }
    map = map->next;
  } while( true );
}


// ===== PurgeResources @ 00028ca2

/* Empties every loaded resource whose handle is unlocked and purgeable.
   These are the master pointer's flags (HLock, HPurge), not the resource
   attributes.
   [source: resource.c]
   ---- analysis note:
   Empties (EmptyHandle) every loaded resource handle that is unlocked and purgeable according to
   its master pointer flags (0x80 locked clear, 0x40 purgeable set - the handle flags HLock/HPurge
   set, not ResAttributes). Leaves 0 in D0; callers ignore it. */

void PurgeResources(void)

{
  int iVar1;
  uint uVar2;
  ResMap *map;
  ResRefEntry *ref;
  ResTypeEntry *pRVar3;
  
  for (map = gResFileList; map != (ResMap *)0x0; map = map->next) {
    pRVar3 = map->types;
    for (uVar2 = 0; uVar2 <= (uint)map->numTypesMinus1; uVar2 = uVar2 + 1) {
      ref = (ResRefEntry *)((long)map->types + ((ulong)(uint)pRVar3->refListOffset - 2));
      for (iVar1 = 0; iVar1 <= pRVar3->countMinus1; iVar1 = iVar1 + 1) {
        if ((((ref->handle != (Handle)0x0) && (*ref->handle != (Ptr)0x0)) &&
            (((ulong)*ref->handle & 0x80000000) == 0)) && (((ulong)*ref->handle & 0x40000000) != 0))
        {
          EmptyHandle(ref->handle);
        }
        ref = ref + 1;
      }
      pRVar3 = pRVar3 + 1;
    }
  }
  return;
}


// ===== EnsureResFileOpen @ 00028d2a

/* Makes sure the disk B file (an odd fileIndex) is open: re-opens it if it
   was closed, or opens it with a disk prompt if it never was.  (The goto
   keeps the re-open at the end of the function, where the original has it.)
   [source: resource.c]
   ---- analysis note:
   Named: makes sure the odd-indexed (disk B) resource file is open, re-opening or prompting for it
    */

void EnsureResFileOpen(void)

{
  ResMap *map;
  
  map = gResFileList;
  while( true ) {
    if (map == (ResMap *)0x0) {
      OpenResFileWithDiskPrompt(RES_FILE_B);
      return;
    }
    if ((map->fileIndex & 1U) != 0) break;
    map = map->next;
  }
  if (map->fileRef == -1) {
    ReopenResFile(map);
    return;
  }
  return;
}


// ===== ClearTraceVector @ 00028d78

/* Supervisor: trace vector ($24) = 0. Only called from AfterDiskCheck_WipeProtection. */

void ClearTraceVector(void)

{
  SupexecRestOfCaller();
  gVectors.trace = (void *)0x0;
  return;
}


// ===== MergeFreeBlocks @ 00028d88

/* b absorbs the free blocks that follow it; returns its new length.
   [source: memory.c]
   ---- analysis note:
   b absorbs the free blocks that follow it; returns its new size. */

long MergeFreeBlocks(HeapBlock *b)

{
  ulong uVar1;
  long *plVar2;
  
  uVar1 = b->sizeFlags;
  for (plVar2 = (long *)((long)&b->sizeFlags + uVar1);
      (plVar2 < (long *)*gHeap && (*(char *)plVar2 == '\0'));
      plVar2 = (long *)(*plVar2 + (long)plVar2)) {
    uVar1 = *plVar2 + uVar1;
  }
  b->sizeFlags = uVar1;
  return uVar1;
}


// ===== FindFreeBlock @ 00028dc0

/* First fit for size bytes of data.  The rest of the block is split off
   when it is at least 12 bytes long; otherwise it becomes padding.
   Returns the block with its pad count in the flags byte, or NULL.
   [source: memory.c]
   ---- analysis note:
   First fit for size + 8 (+1 to even); splits off the rest when >= 12 bytes, else pads. NULL if
   none. */

HeapBlock * FindFreeBlock(long size)

{
  ulong uVar1;
  ulong uVar2;
  HeapBlock *b;
  byte pad;
  HeapBlock *heapEnd;
  ulong *rest;
  
  heapEnd = (HeapBlock *)*gHeap;
  pad = (byte)size & 1;
  uVar1 = (ulong)pad + size + 8;
  for (b = (HeapBlock *)(gHeap + 1); b < heapEnd;
      b = (HeapBlock *)((long)&b->sizeFlags + (b->sizeFlags & 0xffffff))) {
    if (*(char *)&b->sizeFlags == '\0') {
      uVar2 = MergeFreeBlocks(b);
      if (uVar1 <= uVar2) break;
    }
  }
  if (b < heapEnd) {
    uVar1 = b->sizeFlags - uVar1;
    if (uVar1 < 0xc) {
      pad = (char)uVar1 + pad;
    }
    else {
      uVar2 = b->sizeFlags - uVar1;
      rest = (ulong *)((long)b + uVar2);
      b->sizeFlags = uVar2;
      *(undefined1 *)rest = 0;
      *rest = uVar1;
    }
    *(byte *)&b->sizeFlags = pad;
  }
  else {
    b = (HeapBlock *)0x0;
  }
  return b;
}


// ===== FreeBlock @ 00028e56

/* Marks b free and merges it with the free blocks after it.
   [source: memory.c]
   ---- analysis note:
   Marks b free and merges it with the following free blocks. */

void FreeBlock(HeapBlock *b)

{
  *(undefined1 *)&b->sizeFlags = 0;
  MergeFreeBlocks(b);
  return;
}


// ===== NewMasterPointer @ 00028e72

/* An unused master pointer (MoreMasters when there is none), or NULL.
   [source: memory.c]
   ---- analysis note:
   Takes a master pointer from gFreeMasters (MoreMasters when it is empty); NULL if none. */

Handle NewMasterPointer(void)

{
  Handle ppcVar1;
  
  if (gFreeMasters == (Handle)0x0) {
    MoreMasters();
  }
  ppcVar1 = gFreeMasters;
  if (gFreeMasters != (Handle)0x0) {
    gFreeMasters = (Handle)*gFreeMasters;
  }
  return ppcVar1;
}


// ===== AllocHeapBlock @ 00028ea6

/* A handle block of size bytes for master, compacting and then purging the
   heap if need be.  Returns the data pointer, or NULL.
   [source: memory.c]
   ---- analysis note:
   FindFreeBlock, else CompactHeap (and PurgeHeap + CompactHeap) and retry; marks the block 0x80,
   stores master; returns the data pointer (header + 8) or NULL. */

Ptr AllocHeapBlock(long size,Handle master)

{
  HeapBlock *pHVar1;
  ulong uVar2;
  
  pHVar1 = FindFreeBlock(size);
  if (pHVar1 == (HeapBlock *)0x0) {
    uVar2 = CompactHeap(size);
    if ((uVar2 < (ulong)size) || (size == 0)) {
      PurgeHeap(size);
      CompactHeap(size);
    }
    pHVar1 = FindFreeBlock(size);
  }
  if (pHVar1 != (HeapBlock *)0x0) {
    *(byte *)&pHVar1->sizeFlags = *(byte *)&pHVar1->sizeFlags | 0x80;
    pHVar1->master = master;
    pHVar1 = pHVar1 + 1;
  }
  return (Ptr)pHVar1;
}


// ===== ResizeHeapBlock @ 00028f14

/* Gives block b a data size of size bytes: in place when it shrinks or the
   next block is free and big enough, else by moving it.  Returns the data
   pointer, or NULL.
   [source: memory.c]
   ---- analysis note:
   Grows / shrinks b in place (using a following free block) or moves it (AllocHeapBlock,
   BlockMove, FreeBlock); returns the data pointer or NULL. */

Ptr ResizeHeapBlock(HeapBlock *b,long size)

{
  ulong *puVar1;
  HeapBlock *pHVar2;
  long freeSize;
  ulong need;
  ulong len;
  byte pad;
  bool nextFree;
  byte oldFlags;
  
  pad = (byte)size & 1;
  oldFlags = *(byte *)&b->sizeFlags;
  len = b->sizeFlags & 0xffffff;
  need = (ulong)pad + size + 8;
  pHVar2 = (HeapBlock *)((long)&b->sizeFlags + len);
  if ((*(char *)&pHVar2->sizeFlags == '\0') && (pHVar2 < (HeapBlock *)*gHeap)) {
    nextFree = true;
  }
  else {
    nextFree = false;
  }
  if (nextFree) {
    freeSize = MergeFreeBlocks(pHVar2);
  }
  pHVar2 = b;
  if (len < need) {
    if ((!nextFree) || (len + freeSize < need)) {
      *(undefined1 *)&b->sizeFlags = 0x40;
      pHVar2 = (HeapBlock *)AllocHeapBlock(size,b->master);
      if (pHVar2 != (HeapBlock *)0x0) {
        BlockMove(b + 1,pHVar2,len - 8);
        FreeBlock(b);
        pHVar2 = pHVar2 + -1;
        pad = *(byte *)&pHVar2->sizeFlags & 0xf;
      }
      goto LAB_0002902c;
    }
    len = (freeSize + len) - need;
    if (0xb < len) goto LAB_00028fa6;
    pad = (char)len + pad;
    need = len + need;
  }
  else {
    len = len - need;
    if ((len < 0xc) && (!nextFree)) {
      pad = (char)len + pad;
      goto LAB_0002902c;
    }
    if (nextFree) {
      len = freeSize + len;
    }
LAB_00028fa6:
    puVar1 = (ulong *)((long)&b[1].sizeFlags + (ulong)pad + size);
    *(undefined1 *)puVar1 = 0;
    *puVar1 = len;
  }
  b->sizeFlags = need;
LAB_0002902c:
  if (pHVar2 != (HeapBlock *)0x0) {
    *(byte *)&pHVar2->sizeFlags = pad | oldFlags & 0xf0;
    pHVar2 = pHVar2 + 1;
  }
  return (Ptr)pHVar2;
}


// ===== CompactHeap @ 00029052

/* Slides unlocked handle blocks down over the free space, updating their
   master pointers, until a free block of needed bytes exists.  Returns the
   data size of the largest free block seen.
   [source: memory.c]
   ---- analysis note:
   Slides unlocked handle blocks down over free space (updating master pointers) until a free block
   of needed bytes exists; returns the largest free block size - 8. */

long CompactHeap(long needed)

{
  HeapBlock *pHVar1;
  undefined1 uVar2;
  ulong byteCount;
  ulong uVar3;
  ulong uVar4;
  HeapBlock *b;
  HeapBlock *b_00;
  
  pHVar1 = (HeapBlock *)*gHeap;
  b = (HeapBlock *)(gHeap + 1);
  if (*(char *)&b->sizeFlags == '\0') {
    uVar3 = MergeFreeBlocks(b);
    uVar4 = uVar3;
  }
  else {
    uVar4 = 8;
    uVar3 = 0;
  }
  while ((uVar3 < (needed + 9U & 0xfffffe) && (b < pHVar1))) {
    if (*(char *)&b->sizeFlags == '\0') {
      uVar3 = MergeFreeBlocks(b);
      b_00 = (HeapBlock *)((long)&b->sizeFlags + uVar3);
      if (((b_00->sizeFlags & 0x80000000) != 0) && (((ulong)*b_00->master & 0x80000000) == 0)) {
        byteCount = b_00->sizeFlags & 0xffffff;
        BlockMove(b_00,b,byteCount);
        uVar2 = *(undefined1 *)b->master;
        *b->master = (Ptr)(b + 1);
        *(undefined1 *)b->master = uVar2;
        b_00 = (HeapBlock *)((long)&b->sizeFlags + byteCount);
        *(undefined1 *)&b_00->sizeFlags = 0;
        b_00->sizeFlags = uVar3;
        uVar3 = MergeFreeBlocks(b_00);
      }
      b = b_00;
      if (uVar4 < uVar3) {
        uVar4 = uVar3;
      }
    }
    else {
      b = (HeapBlock *)((long)&b->sizeFlags + (b->sizeFlags & 0xffffff));
    }
  }
  return uVar4 - 8;
}


// ===== PurgeHeap @ 00029136

/* Empties unlocked purgeable handles (their master pointers become NULL)
   until a free block of needed bytes exists.
   [source: memory.c]
   ---- analysis note:
   Empties unlocked purgeable handles (master pointer = NULL, block freed) until needed bytes are
   free. */

void PurgeHeap(long needed)

{
  HeapBlock *pHVar1;
  HeapBlock *pHVar2;
  ulong uVar3;
  HeapBlock *b;
  
  pHVar1 = (HeapBlock *)*gHeap;
  b = (HeapBlock *)(gHeap + 1);
  if (*(char *)&b->sizeFlags != '\0') {
    uVar3 = 0;
    goto LAB_00029176;
  }
LAB_00029166:
  do {
    uVar3 = MergeFreeBlocks(b);
LAB_00029176:
    while( true ) {
      while( true ) {
        if (((needed + 9U & 0xfffffe) <= uVar3) || (pHVar1 <= b)) {
          return;
        }
        if (*(char *)&b->sizeFlags != '\0') break;
        uVar3 = MergeFreeBlocks(b);
        pHVar2 = (HeapBlock *)((long)&b->sizeFlags + uVar3);
        if ((((pHVar2->sizeFlags & 0x80000000) != 0) && (((ulong)*pHVar2->master & 0x80000000) == 0)
            ) && (((ulong)*pHVar2->master & 0x40000000) != 0)) {
          *pHVar2->master = (Ptr)0x0;
          *(undefined1 *)&pHVar2->sizeFlags = 0;
          goto LAB_00029166;
        }
        b = pHVar2;
      }
      if ((((b->sizeFlags & 0x80000000) != 0) && (((ulong)*b->master & 0x80000000) == 0)) &&
         (((ulong)*b->master & 0x40000000) != 0)) break;
      b = (HeapBlock *)((long)&b->sizeFlags + (b->sizeFlags & 0xffffff));
    }
    *b->master = (Ptr)0x0;
    *(undefined1 *)&b->sizeFlags = 0;
  } while( true );
}


// ===== MaxMem @ 000291f4

/* Compacts the heap, and purges it as well when that is not enough.  There
   is no return statement: D0 holds needed when the first compaction was
   enough, else CompactHeap's result.
   [source: memory.c]
   ---- analysis note:
   CompactHeap(needed); if that is not enough (or needed == 0) PurgeHeap + CompactHeap. Returns
   needed when
   the first compaction sufficed, else the size after purging. */

long MaxMem(long needed)

{
  ulong uVar1;
  
  uVar1 = CompactHeap(needed);
  if ((uVar1 < (ulong)needed) || (needed == 0)) {
    PurgeHeap(needed);
    needed = CompactHeap(needed);
  }
  return needed;
}


// ===== MoreMasters @ 0002922a

/* Allocates 64 master pointers: the first links the blocks, 63 go free.
   [source: memory.c]
   ---- analysis note:
   Named: allocates a block of 63 master pointers (NewPtr 0x100) and links them into the free list
    */

void MoreMasters(void)

{
  Ptr pcVar1;
  int iVar2;
  
  pcVar1 = NewPtr(0x100);
  if (pcVar1 != (Ptr)0x0) {
    for (iVar2 = 1; iVar2 < 0x3f; iVar2 = iVar2 + 1) {
      *(Ptr *)(pcVar1 + (long)iVar2 * 4) = pcVar1 + (long)(iVar2 + 1) * 4;
    }
    *(Handle *)(pcVar1 + 0xfc) = gFreeMasters;
    gFreeMasters = (Handle)(pcVar1 + 4);
    *(Ptr *)pcVar1 = gMasterBlocks;
    gMasterBlocks = pcVar1;
  }
  return;
}


// ===== NewHandle @ 00029294

/* A new handle of byteCount bytes.
   [source: memory.c]
   ---- analysis note:
   Named: allocates a relocatable block and returns its handle */

Handle NewHandle(Size byteCount)

{
  Handle master;
  Ptr pcVar1;
  
  master = NewMasterPointer();
  if (master != (Handle)0x0) {
    pcVar1 = AllocHeapBlock(byteCount,master);
    *master = pcVar1;
  }
  return master;
}


// ===== DisposeHandle @ 000292be

/* Frees h's block and returns its master pointer to the free chain.
   [source: memory.c]
   ---- analysis note:
   Named: frees a handle's block and returns the master pointer to the free list */

void DisposeHandle(Handle h)

{
  if (h != (Handle)0x0) {
    if (*h != (Ptr)0x0) {
      *(undefined1 *)h = 0;
      FreeBlock((HeapBlock *)(*h + -8));
    }
    *h = (Ptr)gFreeMasters;
    gFreeMasters = h;
  }
  return;
}


// ===== GetHandleSize @ 000292fe

/* The data size of h's block: 0 for a nil or purged handle.
   [source: memory.c]
   ---- analysis note:
   Memory Manager GetHandleSize(h): 0 for a nil or purged handle, else the block size from the
   8-byte HeapBlock header in front of *h: (sizeFlags & 0xFFFFFF) - pad (low nibble of the flags
   byte) - 8. */

Size GetHandleSize(Handle h)

{
  long lVar1;
  ulong pad;
  
  if ((h == (Handle)0x0) || (*h == (Ptr)0x0)) {
    lVar1 = 0;
  }
  else {
    pad = (ulong)(*(byte *)((ulong)(*h + -8) & 0xffffff) & 0xf);
    lVar1 = ((*(ulong *)((ulong)(*h + -8) & 0xffffff) & 0xffffff) - pad) + -8;
  }
  return lVar1;
}


// ===== SetHandleSize @ 0002934c

/* Resizes h's block, keeping the master pointer's flags.
   [source: memory.c]
   ---- analysis note:
   Named: resizes the block of a handle (keeps the flag byte) */

void SetHandleSize(Handle h,Size newSize)

{
  undefined1 uVar1;
  Ptr pcVar2;
  
  if ((h != (Handle)0x0) && (*h != (Ptr)0x0)) {
    uVar1 = *(undefined1 *)h;
    *(undefined1 *)h = 0;
    pcVar2 = ResizeHeapBlock((HeapBlock *)(*h + -8),newSize);
    *h = pcVar2;
    *(undefined1 *)h = uVar1;
  }
  return;
}


// ===== ReallocHandle @ 00029394

/* Gives h a new, empty block of byteCount bytes.
   [source: memory.c]
   ---- analysis note:
   Named: empties then reallocates the block of a handle with a new size */

void ReallocHandle(Handle h,Size byteCount)

{
  Ptr pcVar1;
  
  if (*h != (Ptr)0x0) {
    EmptyHandle(h);
  }
  pcVar1 = AllocHeapBlock(byteCount,h);
  *h = pcVar1;
  return;
}


// ===== EmptyHandle @ 000293c6

/* Frees h's block; the master pointer stays allocated and becomes NULL.
   [source: memory.c]
   ---- analysis note:
   Named: frees the block of a handle but keeps the master pointer (NIL) */

void EmptyHandle(Handle h)

{
  if ((h != (Handle)0x0) && (*h != (Ptr)0x0)) {
    *(undefined1 *)h = 0;
    FreeBlock((HeapBlock *)(*h + -8));
    *h = (Ptr)0x0;
  }
  return;
}


// ===== MaybeMoveHHi @ 000293f6

/* Moves an unlocked handle's block up the heap: first slides the unlocked
   handle blocks above it down over the free space, then moves the block into
   the free space that gathered above them (before HLock of a resource).
   [source: memory.c]
   ---- analysis note:
   Moves an unlocked handle's block up into free space higher in the heap (compaction helper, used
   before HLock for locked resources). */

void MaybeMoveHHi(Handle h)

{
  HeapBlock *pHVar1;
  Ptr srcPtr;
  undefined1 uVar2;
  HeapBlock *srcPtr_00;
  long byteCount;
  ulong uVar3;
  byte bVar5;
  ulong uVar4;
  HeapBlock *b;
  
  if (((ulong)*h & 0x80000000) == 0) {
    pHVar1 = (HeapBlock *)*gHeap;
    b = (HeapBlock *)((ulong)(*h + -8) & 0xffffff);
    do {
      b = (HeapBlock *)((long)&b->sizeFlags + (b->sizeFlags & 0xffffff));
      while( true ) {
        if (pHVar1 <= b) goto LAB_000294ac;
        if (*(char *)&b->sizeFlags != '\0') break;
        uVar3 = MergeFreeBlocks(b);
        srcPtr_00 = (HeapBlock *)((long)&b->sizeFlags + uVar3);
        if ((pHVar1 <= srcPtr_00) ||
           (((srcPtr_00->sizeFlags & 0x80000000) == 0 ||
            (((ulong)*srcPtr_00->master & 0x80000000) != 0)))) goto LAB_000294ac;
        uVar4 = srcPtr_00->sizeFlags & 0xffffff;
        BlockMove(srcPtr_00,b,uVar4);
        uVar2 = *(undefined1 *)b->master;
        *b->master = (Ptr)(b + 1);
        *(undefined1 *)b->master = uVar2;
        b = (HeapBlock *)((long)&b->sizeFlags + uVar4);
        *(undefined1 *)&b->sizeFlags = 0;
        b->sizeFlags = uVar3;
      }
    } while (((b->sizeFlags & 0x80000000) != 0) && (((ulong)*b->master & 0x80000000) == 0));
LAB_000294ac:
    uVar3 = GetHandleSize(h);
    bVar5 = (byte)(uVar3 & 1);
    byteCount = (uVar3 & 1) + uVar3;
    uVar3 = byteCount + 8;
    if ((b < pHVar1) && (*(char *)&b->sizeFlags == '\0')) {
      uVar4 = MergeFreeBlocks(b);
      if (uVar3 <= uVar4) {
        uVar2 = *(undefined1 *)h;
        *(undefined1 *)h = 0;
        srcPtr = *h;
        pHVar1 = (HeapBlock *)(srcPtr + -8);
        uVar4 = b->sizeFlags - uVar3;
        if (uVar4 < 0xc) {
          bVar5 = (char)uVar4 + bVar5;
          uVar3 = uVar4 + uVar3;
        }
        else {
          b->sizeFlags = uVar4;
          b = (HeapBlock *)(uVar4 + (long)b);
        }
        BlockMove(srcPtr,b + 1,byteCount);
        b->sizeFlags = uVar3;
        *(byte *)&b->sizeFlags = *(byte *)&pHVar1->sizeFlags & 0xf0;
        *(byte *)&b->sizeFlags = bVar5 | *(byte *)&b->sizeFlags;
        b->master = h;
        FreeBlock(pHVar1);
        *h = (Ptr)(b + 1);
        *(undefined1 *)h = uVar2;
      }
    }
  }
  return;
}


// ===== HLock @ 00029578

/* Named: sets the lock bit (0x80) of a handle */

void HLock(Handle h)

{
  if ((h != (Handle)0x0) && (*h != (Ptr)0x0)) {
    *(byte *)h = *(byte *)h | 0x80;
  }
  return;
}


// ===== HUnlock @ 0002959a

/* Named: clears the lock bit of a handle */

void HUnlock(Handle h)

{
  if ((h != (Handle)0x0) && (*h != (Ptr)0x0)) {
    *(byte *)h = *(byte *)h & 0x7f;
  }
  return;
}


// ===== HPurge @ 000295bc

/* Named: sets the purgeable bit (0x40) of a handle */

void HPurge(Handle h)

{
  if ((h != (Handle)0x0) && (*h != (Ptr)0x0)) {
    *(byte *)h = *(byte *)h | 0x40;
  }
  return;
}


// ===== HNoPurge @ 000295de

/* Named: clears the purgeable bit of a handle */

void HNoPurge(Handle h)

{
  if ((h != (Handle)0x0) && (*h != (Ptr)0x0)) {
    *(byte *)h = *(byte *)h & 0xbf;
  }
  return;
}


// ===== HSetRBit @ 00029600

/* Named: sets the resource bit (0x20) of a handle */

void HSetRBit(Handle h)

{
  *(byte *)h = *(byte *)h | 0x20;
  return;
}


// ===== HClrRBit @ 00029614

/* Named: clears the resource bit of a handle */

void HClrRBit(Handle h)

{
  *(byte *)h = *(byte *)h & 0xdf;
  return;
}


// ===== NewPtr @ 00029628

/* A non-relocatable block of size bytes, or NULL.
   [source: memory.c]
   ---- analysis note:
   Memory Manager NewPtr(byteCount): MaxMem(byteCount) (compact / purge), FindFreeBlock (first fit);
   marks the block as a pointer block (flags bit 0x40) and returns the address after the 8-byte
   header, or nil. */

Ptr NewPtr(Size byteCount)

{
  HeapBlock *pHVar1;
  
  MaxMem(byteCount);
  pHVar1 = FindFreeBlock(byteCount);
  if (pHVar1 != (HeapBlock *)0x0) {
    *(byte *)&pHVar1->sizeFlags = *(byte *)&pHVar1->sizeFlags | 0x40;
    pHVar1 = pHVar1 + 1;
  }
  return (Ptr)pHVar1;
}


// ===== DisposePtr @ 0002965e

/* Named: frees a non-relocatable block allocated by NewPtr */

void DisposePtr(Ptr p)

{
  FreeBlock((HeapBlock *)(p + -8));
  return;
}


// ===== GetPtrSize @ 00029676

/* The data size of p's block.
   [source: memory.c]
   ---- analysis note:
   Named: size of a NewPtr block (header length minus padding) */

Size GetPtrSize(Ptr p)

{
  long lVar1;
  ulong pad;
  
  if (p == (Ptr)0x0) {
    lVar1 = 0;
  }
  else {
    pad = (ulong)((byte)p[-8] & 0xf);
    lVar1 = ((*(ulong *)(p + -8) & 0xffffff) - pad) + -8;
  }
  return lVar1;
}


// ===== HandToHand @ 000296ac

/* Replaces *theHndl by a copy of itself.
   [source: memory.c]
   ---- analysis note:
   Named: replaces *h by a new handle holding a copy of its data */

void HandToHand(Handle *theHndl)

{
  Size byteCount;
  Handle ppcVar1;
  
  byteCount = GetHandleSize(*theHndl);
  ppcVar1 = NewHandle(byteCount);
  if (ppcVar1 != (Handle)0x0) {
    BlockMove(**theHndl,*ppcVar1,byteCount);
    *theHndl = ppcVar1;
  }
  return;
}


// ===== PtrToHand @ 000296fc

/* dstHndl = a new handle holding a copy of size bytes at srcPtr.
   [source: memory.c]
   ---- analysis note:
   Named: creates a new handle holding a copy of a buffer */

void PtrToHand(void *srcPtr,Handle *dstHndl,long size)

{
  Handle ppcVar1;
  
  ppcVar1 = NewHandle(size);
  *dstHndl = ppcVar1;
  if (ppcVar1 != (Handle)0x0) {
    BlockMove(srcPtr,**dstHndl,size);
  }
  return;
}


// ===== PtrAndHand @ 00029732

/* Appends size bytes at p to h.
   [source: memory.c]
   ---- analysis note:
   Named: appends a buffer to a handle */

void PtrAndHand(void *ptr1,Handle hand2,long size)

{
  Size SVar1;
  
  SVar1 = GetHandleSize(hand2);
  SetHandleSize(hand2,size + SVar1);
  BlockMove(ptr1,*hand2 + SVar1,size);
  return;
}


// ===== HandAndHand @ 0002977e

/* Appends the contents of aHndl to bHndl.
   [source: memory.c]
   ---- analysis note:
   Named: appends the data of one handle to another */

void HandAndHand(Handle hand1,Handle hand2)

{
  Size byteCount;
  Size SVar1;
  
  byteCount = GetHandleSize(hand1);
  SVar1 = GetHandleSize(hand2);
  SetHandleSize(hand2,byteCount + SVar1);
  BlockMove(*hand1,*hand2 + SVar1,byteCount);
  return;
}


// ===== InitMemoryManager @ 000297dc

/* Takes all free memory but 10000 bytes for the heap and creates the first
   master pointers.  gMemSizeClass records how much there was.
   [source: memory.c]
   ---- analysis note:
   Named: supervisor setup, Malloc()s the heap (0x38004) and creates the first master pointers */

void InitMemoryManager(void)

{
  ulong size;
  void *pvVar1;
  
  pvVar1 = Malloc(-1);
  size = (long)pvVar1 - 10000U & 0xfffffe;
  if (size < 0xfa000) {
    if (size < 0x7d000) {
      gMemSizeClass = MEM_SMALL;
    }
    else {
      gMemSizeClass = MEM_MEDIUM;
    }
  }
  else {
    gMemSizeClass = MEM_LARGE;
  }
  gHeap = Malloc(size);
  *gHeap = (long)gHeap + (size - 0xc);
  *(undefined1 *)*gHeap = 0;
  *(undefined4 *)*gHeap = 0xc;
  *(undefined1 *)(gHeap + 1) = 0;
  gHeap[1] = size - 0x10;
  MoreMasters();
  return;
}


// ===== FreeHeapMemory @ 000298a8

/* Returns the heap to GEMDOS.
   [source: memory.c]
   ---- analysis note:
   Named: Mfree(0x38004) the whole heap on exit */

void FreeHeapMemory(void)

{
  Mfree(gHeap);
  return;
}


// ===== SeaBattleStep @ 000298be

/* One sea battle on block (kept in A3; A5 = 0x37D1C engine base, A4 = soft stack at fp-4). Moves
   both ships and broadsides until block->event is set; leaves via SeaBattleStepExit.
   Game rules, see analysis/game_rules.md
   A5 offset fields (A5 = gEngineA5Base 0x37D1C; ofs = &global - A5):
     mainOfs +0x80 (0x2788) -> gMainTables: speed[type][sector] (+type*16), aiManoeuvre (+0x80)
     spriteFrameOfs +0x84 (0x6772) -> gSpriteFrame[8]: 1 player ship, 3 enemy ship, 4/5 shot splash,
   2/0 hits
     moveHistoryOfs +0x86 (0x680E) -> gMoveHistory_gLandUnits byte 0 (best other ship index, -1 =
   none)
     resultOfs +0x8A (0x6CA0) -> gEngineResult (event)
     partyOfs +0x94 (0x2F3) -> gParty - 1: +3 crew, +5 cannon, +0xF shipCount, +0x14 ships[]
     panelOfs +0x9C (-0x72E, SeaBattle) -> gSeaPanelLayout: +8/+0xA speed x, +0xE speedY
     tileMapOfs +0x4A (0x688E, SeaBattle) -> gScreenTiles[25][40]
     (helpers: cityOfs +0x46 = gCurrentCity, enemyShipOfs +0x98 = gEncounterShip, per call)
   ---- C version (seaeng.c, C_CODE):
   one leg of a sea battle. Runs frames (at least 4 VBLs each, the
   steering, both ships, the broadsides, the wind, the enemy AI, the sprites
   and the queued sound) until a frame sets block->event. Then it writes the
   event to gEngineResult, the flagship's crew, cannon and ships[0] (type and
   damage) to gParty, and to gMoveHistory_gLandUnits[0] the ship that would
   be left behind when fleeing (-1 for none), and returns. Frame 0 sets up
   both ships (InitBattleShips). */

void SeaBattleStep(SeaBattleBlock *battle)

{
  byte bVar1;
  int iVar2;
  long lVar3;
  ulong uVar4;
  Point PVar5;
  int iVar6;
  short sVar7;
  ushort uVar8;
  uint uVar9;
  ushort uVar10;
  ushort *exprSp;
  ushort *puVar11;
  ushort *puVar12;
  uint *puVar13;
  bool bVar14;
  char cVar15;
  char cVar16;
  byte abStackY_e8 [128];
  ushort expr4;
  ushort expr3;
  ushort exprNext;
  ushort exprTop;
  byte *savedSp;
  
  savedSp = abStackY_e8 + 0x84;
  do {
    battle->event = 0;
    battle->queuedSound = SND_NONE;
    if (battle->frames == 0) {
      InitBattleShips(battle,(ushort *)&savedSp,gEngineA5Base);
      SeaBattleDrawStatusNumbers(battle,gEngineA5Base);
    }
    if (battle->frames == 2) {
      WaitTicksReg(5);
    }
    battle->frames = battle->frames + 1;
    exprTop = battle->idleFrames + 1;
    battle->idleFrames = exprTop;
    if (0x5dc < (int)exprTop) {
      battle->event = 8;
    }
    for (iVar6 = 4; iVar6 < 8; iVar6 = iVar6 + 1) {
      exprTop = 0x11;
      if (5 < iVar6) {
        exprTop = 0x16;
      }
      exprNext = battle->spriteFrameOfs;
                    /* A5[spriteFrameOfs + i] = gSpriteFrame[i], i 4..7 (0x11 for 4/5, 0x16 for 6/7)
                        */
      gEngineA5Base[(int)(exprNext + iVar6)] = (byte)exprTop;
    }
    lVar3 = gVblCount;
    PVar5 = GetSteeringInput(STEER_MODE_HEADING,battle->playerHeading);
    exprTop = PVar5.v;
    uVar8 = PVar5.h;
    exprNext = uVar8;
    exprSp = &exprNext;
    if ((battle->frames & 1U) == 0) {
      exprNext = battle->playerTurnRate * uVar8;
      battle->playerHeading = exprNext + battle->playerHeading & 0xff;
      exprSp = &exprTop;
    }
    *exprSp = -*exprSp;
    battle->scratch = *exprSp;
    iVar6 = battle->scratch;
    bVar14 = false;
    iVar2 = iVar6;
    if (iVar6 < 0) {
      iVar2 = -iVar6;
      bVar14 = iVar2 < 0;
    }
    if ((((iVar2 != 0 && (iVar6 < 0 && SBORROW2(0,iVar6)) == bVar14) && (uVar8 == 0)) &&
        (*exprSp = battle->scratch, battle->playerSails != *exprSp)) && (battle->sailChange == 0)) {
      battle->event = 10;
      battle->sailChange = 1;
    }
    if (battle->sailChange < 1) {
      if (0 < battle->playerReload) {
        uVar8 = battle->playerReload - 1;
        *exprSp = uVar8;
        battle->playerReload = uVar8;
        if (*exprSp == 0) {
          if (battle->playerShotTimer == 0) {
            battle->event = 2;
          }
          else {
            battle->playerReload = 1;
          }
        }
      }
    }
    else {
      uVar8 = battle->sailChange + 1;
      *exprSp = uVar8;
      battle->sailChange = uVar8;
      if (0x3f < (int)*exprSp) {
        battle->playerSails = -battle->playerSails;
        battle->sailChange = 0;
        battle->event = 0xb;
      }
    }
    *exprSp = battle->playerHeading + 8;
    *exprSp = *exprSp - battle->windDir;
    *exprSp = *exprSp >> 4 & 0xf;
    *exprSp = *exprSp + battle->mainOfs;
                    /* A5[mainOfs + playerType * 16 + sector] =
                       gMainTables.speed[playerType][sector], sector = ((heading + 8 - windDir) >>
                       4) & 0xF */
    *exprSp = (int)(char)gEngineA5Base[(int)(*exprSp + battle->playerType * 0x10)] << 2;
    *exprSp = *exprSp - (battle->playerDamage >> 2);
    if (0 < battle->playerSails) {
      *exprSp = *exprSp + ((int)*exprSp >> 1);
    }
    *exprSp = *exprSp << 3;
    exprSp[-1] = 8;
    exprSp[-2] = battle->windStrength;
    puVar11 = exprSp + -3;
    *puVar11 = 3;
    *puVar11 = *puVar11 - battle->playerTurnRate;
    puVar12 = exprSp + -1;
    *puVar12 = *puVar12 - *puVar11 * exprSp[-2];
    iVar6 = SDiv(*puVar12,*exprSp);
    if (0x50 < iVar6) {
      iVar6 = 0x50;
    }
    if (iVar6 < -0x18) {
      iVar6 = -0x18;
    }
    battle->speed = iVar6;
                    /* A5[panelOfs + 0xE] = gSeaPanelLayout.speedY */
                    /* A5[panelOfs + 8] = gSeaPanelLayout.playerSpeedX */
    MoveTo(*(short *)(gEngineA5Base + (long)battle->panelOfs + 8),
           *(short *)(gEngineA5Base + (long)battle->panelOfs + 14));
    DrawNumberPaddedReg(battle->speed >> 2,2);
    battle->scratch = battle->playerHeading;
    if (battle->speed < 0) {
      iVar6 = battle->speed;
      if (iVar6 < 0) {
        iVar6 = -iVar6;
      }
      battle->speed = iVar6;
      battle->scratch = battle->windDir;
    }
    *exprSp = battle->playerX;
    exprSp[-1] = battle->speed;
    sVar7 = SinMul(battle->scratch,exprSp[-1]);
    battle->playerX = *exprSp + sVar7;
    *exprSp = battle->playerY;
    exprSp[-1] = battle->speed;
    sVar7 = CosMulReg(battle->scratch,exprSp[-1]);
    *exprSp = *exprSp - sVar7;
    battle->playerY = *exprSp;
    *exprSp = battle->playerX;
    *exprSp = *exprSp - battle->viewX;
    uVar8 = *exprSp;
    *exprSp = (int)uVar8 >> 5;
    battle->dx = (int)uVar8 >> 5;
    uVar8 = *exprSp;
    if (0x138 < (int)uVar8) {
      uVar8 = 0;
    }
    if ((int)uVar8 < 0x20) {
      uVar8 = 0;
    }
    if (uVar8 == 0) {
      SeaBattleRecenterOrEscape(battle,exprSp,gEngineA5Base);
    }
    gSpriteX[1] = *exprSp;
    *exprSp = battle->playerY;
    *exprSp = *exprSp - battle->viewY;
    uVar8 = *exprSp;
    *exprSp = (int)uVar8 >> 6;
    battle->dy = (int)uVar8 >> 6;
    uVar8 = *exprSp;
    if (0xb2 < (int)uVar8) {
      uVar8 = 0;
    }
    if ((int)uVar8 < 0x34) {
      uVar8 = 0;
    }
    if (uVar8 == 0) {
      SeaBattleRecenterOrEscape(battle,exprSp,gEngineA5Base);
    }
    gSpriteY[1] = *exprSp;
    uVar9 = battle->playerHeading + 8U >> 4 & 0xf;
    if (2 < battle->playerType) {
      uVar9 = uVar9 + 0x30;
    }
    *exprSp = uVar9;
                    /* A5[spriteFrameOfs + 1] = gSpriteFrame[1] (player ship) */
    gEngineA5Base[battle->spriteFrameOfs + 1] = (byte)*exprSp;
    if (0 < battle->fort) {
      *exprSp = battle->dx;
      *exprSp = *exprSp - 0x10;
      *exprSp = *exprSp >> 3;
      puVar13 = exprSp + -1;
      *puVar13 = battle->dy;
      *puVar13 = *puVar13 - 0x2c;
      exprSp[-1] = *puVar13 >> 3;
      *exprSp = *exprSp + exprSp[-1] * 0x28;
                    /* A5[tileMapOfs + row * 40 + col] = gScreenTiles[row][col] */
      *exprSp = gEngineA5Base[(int)(*exprSp + battle->tileMapOfs)] & 8;
      if (*exprSp != 8) {
        battle->event = 8;
        *exprSp = battle->range;
        if ((int)*exprSp < 2000) {
          battle->event = 5;
        }
      }
    }
    if (battle->playerShotTimer == 0) {
      gSpriteX[4] = 0;
      gSpriteX[6] = 0;
      gSpriteX[2] = 0;
      battle->playerShotHit = 0;
      cVar15 = '\0';
      bVar14 = true;
      cVar16 = '\0';
      IsFireButton();
      if (((!bVar14 && cVar16 == cVar15) && (battle->playerReload == 0)) && (0 < battle->playerGuns)
         ) {
        battle->playerShotTimer = -0x30;
        *exprSp = battle->playerHeading;
        *exprSp = *exprSp - battle->bearing;
        cVar16 = (char)*exprSp;
        cVar15 = -(cVar16 != '\0');
        if ('\0' < cVar16) {
          cVar15 = cVar16 != '\0';
        }
        *exprSp = (int)cVar15 << 6;
        battle->playerShotDir = *exprSp + (battle->playerHeading + 8U & 0xf0);
        battle->playerShotX = battle->playerX;
        battle->playerShotY = battle->playerY;
        battle->playerShotRange = 19999;
        *exprSp = 0x90;
        *exprSp = *exprSp + battle->playerQuality * -8;
        uVar8 = *exprSp;
        if ((int)uVar8 < 0) {
          uVar8 = -uVar8;
        }
        battle->playerReload = uVar8;
        battle->queuedSound = SND_CANNON;
        battle->event = 1;
      }
    }
    else {
      uVar9 = battle->playerShotTimer + 0x18;
      if ((long)((ulong)uVar9 << 0x10) < 0) {
        uVar9 = -uVar9;
      }
      *exprSp = uVar9;
      *exprSp = *exprSp - 0x18;
      uVar8 = *exprSp;
      if ((int)uVar8 < 0) {
        uVar8 = -uVar8;
      }
      *exprSp = uVar8;
      battle->scratch = uVar8;
      if ((int)((uint)battle->playerShotRange >> 7) < (int)*exprSp) {
        battle->scratch = (uint)battle->playerShotRange >> 7;
      }
      *exprSp = battle->playerShotX;
      *exprSp = *exprSp - battle->viewX;
      gSpriteX[6] = (int)*exprSp >> 5;
      if (battle->playerShotHit != 0) {
        gSpriteX[2] = gSpriteX[3];
        gSpriteY[2] = gSpriteY[3];
        gSpriteX[6] = 0;
      }
      *exprSp = battle->playerShotY;
      *exprSp = *exprSp - battle->viewY;
      gSpriteY[6] = (int)*exprSp >> 6;
      if (201 < gSpriteY[6]) {
        gSpriteY[6] = 0;
      }
      if (gSpriteY[6] < 0x32) {
        gSpriteY[6] = 0;
      }
      *exprSp = gSpriteY[6];
      *exprSp = *exprSp - battle->scratch;
      gSpriteY[4] = *exprSp;
      gSpriteX[4] = gSpriteX[6];
      if (battle->playerShotTimer < 1) {
        battle->playerShotTimer = battle->playerShotTimer + 1;
        *exprSp = battle->playerShotX;
        exprSp[-1] = 0x80;
        sVar7 = SinMul(battle->playerShotDir,exprSp[-1]);
        battle->playerShotX = *exprSp + sVar7;
        *exprSp = battle->playerShotY;
        exprSp[-1] = 0x80;
        sVar7 = CosMulReg(battle->playerShotDir,exprSp[-1]);
        *exprSp = *exprSp - sVar7;
        battle->playerShotY = *exprSp;
        *exprSp = battle->playerShotX;
        *exprSp = *exprSp - battle->enemyX;
        uVar8 = *exprSp;
        if ((int)uVar8 < 0) {
          uVar8 = -uVar8;
        }
        *exprSp = uVar8;
        battle->scratch = uVar8;
        puVar11 = exprSp + -1;
        *puVar11 = battle->playerShotY;
        *puVar11 = *puVar11 - battle->enemyY;
        uVar8 = *puVar11;
        if ((int)uVar8 < 0) {
          uVar8 = -uVar8;
        }
        exprSp[-1] = uVar8;
        exprSp[-2] = uVar8;
        if (battle->scratch < (int)exprSp[-2]) {
          uVar8 = *exprSp;
          *exprSp = exprSp[-1];
          exprSp[-1] = uVar8;
        }
        uVar8 = *exprSp + (exprSp[-1] >> 1);
        *exprSp = uVar8;
        battle->scratch = uVar8;
        if (battle->playerShotRange < (int)*exprSp) {
          battle->playerShotTimer = 1;
          *exprSp = battle->playerShotRange;
          puVar11 = exprSp + -1;
          *puVar11 = 500;
          exprSp[-2] = battle->skill;
          *puVar11 = *puVar11 + exprSp[-2] * -0x4b;
          if ((int)*exprSp < (int)*puVar11) {
            if (battle->fort == 0) {
              *exprSp = battle->enemyDamage;
              exprSp[-1] = battle->playerGuns << 2;
              uVar9 = SDiv(battle->enemyType + 2,exprSp[-1]);
              exprSp[-1] = uVar9;
              if (battle->enemySails == 0) {
                exprSp[-1] = exprSp[-1] >> 1;
              }
              battle->enemyDamage = *exprSp + exprSp[-1];
            }
            battle->idleFrames = 0;
            battle->enemyTargetHeading = battle->windDir;
            uVar8 = battle->enemyCrew;
            *exprSp = uVar8;
            exprSp[-1] = uVar8;
            exprSp[-1] = battle->playerGuns * exprSp[-1];
            sVar7 = SDiv(battle->enemyType + 3,exprSp[-1]);
            exprSp[-1] = sVar7 << 2;
            sVar7 = RandomMod(0x40);
            *exprSp = *exprSp - (exprSp[-1] + sVar7 >> 6);
            battle->enemyCrew = *exprSp;
            uVar8 = battle->enemyGuns;
            *exprSp = uVar8;
            exprSp[-1] = uVar8 << 2;
            exprSp[-1] = battle->playerGuns * exprSp[-1];
            uVar8 = SDiv(battle->enemyType + 3,exprSp[-1]);
            exprSp[-1] = uVar8;
            sVar7 = RandomMod(0x40);
            *exprSp = *exprSp - (exprSp[-1] + sVar7 >> 6);
            battle->enemyGuns = *exprSp;
            SeaBattleDrawStatusNumbers(battle,gEngineA5Base);
            battle->queuedSound = SND_SHIP_HIT;
            battle->playerShotHit = 1;
          }
          else {
            battle->queuedSound = SND_SHOT_MISS;
          }
          battle->playerShotRange = 0;
        }
        else {
          battle->playerShotRange = battle->scratch;
        }
      }
      else {
        uVar9 = battle->playerShotTimer + 1U & 0xf;
        battle->playerShotTimer = uVar9;
        if (uVar9 != 0) {
          if (battle->playerShotHit == 0) {
            uVar8 = (uVar9 >> 2) + 0x16;
            iVar6 = 4;
            gSpriteX[6] = 0;
          }
          else {
            uVar8 = (uVar9 >> 2) + 0x1d;
            iVar6 = 2;
          }
          *exprSp = uVar8;
                    /* A5[spriteFrameOfs + slot] = gSpriteFrame[slot]: 4 = player shot splash, 2 =
                       hit on the enemy */
          gEngineA5Base[iVar6 + battle->spriteFrameOfs] = (byte)*exprSp;
        }
      }
    }
    uVar8 = battle->enemyReload;
    *exprSp = uVar8;
    cVar15 = -(uVar8 != 0);
    if (0 < (int)uVar8) {
      cVar15 = uVar8 != 0;
    }
    *exprSp = *exprSp - (int)cVar15;
    battle->enemyReload = *exprSp;
    *exprSp = (uint)battle->range >> 7;
    battle->speed = battle->speed * *exprSp;
    *exprSp = battle->playerX;
    exprSp[-1] = battle->speed;
    sVar7 = SinMul(battle->playerHeading,exprSp[-1]);
    *exprSp = *exprSp + sVar7;
    *exprSp = *exprSp - battle->enemyX;
    battle->dx = *exprSp;
    *exprSp = battle->playerY;
    exprSp[-1] = battle->speed;
    sVar7 = CosMulReg(battle->playerHeading,exprSp[-1]);
    *exprSp = *exprSp - sVar7;
    *exprSp = *exprSp - battle->enemyY;
    battle->dy = *exprSp;
    *exprSp = battle->dx;
    sVar7 = Atan2(*exprSp,-battle->dy);
    battle->bearing = sVar7 >> 1;
    uVar8 = battle->dx;
    if ((int)uVar8 < 0) {
      uVar8 = -uVar8;
    }
    *exprSp = uVar8;
    battle->scratch = uVar8;
    uVar8 = battle->dy;
    if ((int)uVar8 < 0) {
      uVar8 = -uVar8;
    }
    exprSp[-1] = uVar8;
    exprSp[-2] = uVar8;
    if (battle->scratch < (int)exprSp[-2]) {
      uVar8 = *exprSp;
      *exprSp = exprSp[-1];
      exprSp[-1] = uVar8;
    }
    battle->range = *exprSp + (exprSp[-1] >> 1);
    *exprSp = battle->range;
    exprSp[-1] = 500;
    if ((int)*exprSp < (int)(exprSp[-1] + battle->fort * 0x200)) {
      battle->event = 5;
    }
    *exprSp = battle->frames;
    if ((*exprSp & 0x3ff) == 0) {
      *exprSp = battle->windDir;
      sVar7 = RandomMod(3);
      battle->scratch = *exprSp + (sVar7 + -1) * 0x10 & 0xff;
      *exprSp = battle->windDir;
      if (battle->scratch != *exprSp) {
        battle->windDir = battle->scratch;
        *exprSp = battle->windStrength;
        sVar7 = RandomMod(4);
        iVar6 = *exprSp + (sVar7 + -1 >> 1);
        if (2 < iVar6) {
          iVar6 = 2;
        }
        if (iVar6 < 0) {
          iVar6 = 0;
        }
        battle->windStrength = iVar6;
        battle->event = 4;
      }
    }
    *exprSp = battle->range;
    if (8000 < (int)*exprSp) {
      battle->event = 6;
    }
    if (battle->fort == 0) {
      if ((battle->frames & 0x3fU) == 0) {
        *exprSp = battle->range;
        *exprSp = *exprSp + (battle->frames & 0x7fU) * -8;
        *exprSp = *exprSp + (*exprSp >> 2) >> 0xc;
        *exprSp = *exprSp * 0x1b;
        exprSp[-1] = ((uint)battle->playerDamage >> 1) + 1;
        if (battle->enemyDamage < (int)exprSp[-1]) {
          *exprSp = *exprSp + 9;
        }
        exprSp[-1] = battle->playerDamage << 1;
        if (battle->enemyDamage < (int)exprSp[-1]) {
          *exprSp = *exprSp + 9;
        }
        exprSp[-1] = ((uint)battle->playerGuns >> 1) + 1;
        if ((int)exprSp[-1] < battle->enemyGuns) {
          *exprSp = *exprSp + 3;
        }
        exprSp[-1] = battle->playerGuns << 1;
        if ((int)exprSp[-1] < battle->enemyGuns) {
          *exprSp = *exprSp + 3;
        }
        exprSp[-1] = battle->enemyCrew;
        battle->scratch = battle->enemyQuality * exprSp[-1] >> 3;
        exprSp[-1] = ((uint)battle->playerCrew >> 1) + 1;
        if ((int)exprSp[-1] < battle->scratch) {
          *exprSp = *exprSp + 1;
        }
        exprSp[-1] = battle->playerCrew << 1;
        if ((int)exprSp[-1] < battle->scratch) {
          *exprSp = *exprSp + 1;
        }
        if ((*exprSp == 0) && (exprSp[-1] = battle->range, (int)exprSp[-1] < 0x400)) {
          battle->event = 9;
        }
        *exprSp = *exprSp + battle->mainOfs;
                    /* A5[mainOfs + 0x80 + idx] = gMainTables.aiManoeuvre (flat byte index idx) */
        battle->aiStance = (uint)gEngineA5Base[(int)(*exprSp + 0x80)];
        if (battle->event == 0) {
          uVar9 = battle->aiStance & 1U ^ 1;
          *exprSp = uVar9;
          exprSp[-1] = uVar9;
          if (battle->enemySails != exprSp[-1]) {
            battle->event = 0xc;
          }
          battle->enemySails = *exprSp;
        }
        *exprSp = battle->bearing;
        *exprSp = *exprSp + battle->aiStance * 0x40;
        exprSp[-1] = battle->aiStance;
        if (exprSp[-1] == 1) {
          puVar11 = exprSp + -1;
          *puVar11 = *exprSp;
          *puVar11 = *puVar11 - battle->enemyHeading;
          uVar8 = (ushort)(char)*puVar11;
          if ((int)uVar8 < 0) {
            uVar8 = -uVar8;
          }
          exprSp[-1] = uVar8;
          if (0x40 < (int)exprSp[-1]) {
            *exprSp = *exprSp + 0x80;
          }
          puVar11 = exprSp + -1;
          *puVar11 = *exprSp;
          *puVar11 = *puVar11 - battle->windDir;
          uVar8 = (ushort)(char)*puVar11;
          if ((int)uVar8 < 0) {
            uVar8 = -uVar8;
          }
          exprSp[-1] = uVar8;
          if (0x5f < (int)exprSp[-1]) {
            *exprSp = *exprSp + 0x80;
          }
        }
        else {
          *exprSp = *exprSp - battle->windDir;
          uVar8 = (int)(char)*exprSp + 0x50;
          if (0xa0 < (int)uVar8) {
            uVar8 = 0xa0;
          }
          if ((int)uVar8 < 0) {
            uVar8 = 0;
          }
          *exprSp = uVar8;
          *exprSp = *exprSp - 0x50;
          *exprSp = *exprSp + battle->windDir;
        }
        battle->enemyTargetHeading = *exprSp & 0xf0;
      }
      if ((battle->frames & 1U) == 0) {
        *exprSp = battle->enemyTargetHeading;
        *exprSp = *exprSp - battle->enemyHeading;
        cVar16 = (char)*exprSp;
        cVar15 = -(cVar16 != '\0');
        if ('\0' < cVar16) {
          cVar15 = cVar16 != '\0';
        }
        *exprSp = (int)cVar15;
        *exprSp = battle->enemyTurnRate * *exprSp;
        battle->enemyHeading = *exprSp + battle->enemyHeading;
      }
      *exprSp = battle->enemyHeading + 8;
      *exprSp = *exprSp - battle->windDir;
      *exprSp = *exprSp >> 4 & 0xf;
      *exprSp = *exprSp + battle->mainOfs;
                    /* A5[mainOfs + enemyType * 16 + sector] = gMainTables.speed[enemyType][sector]
                        */
      *exprSp = (int)(char)gEngineA5Base[(int)(*exprSp + battle->enemyType * 0x10)];
      if (battle->skill == 0) {
        *exprSp = *exprSp - 1;
      }
      *exprSp = *exprSp << 2;
      *exprSp = *exprSp - (battle->enemyDamage >> 2);
      if (0 < battle->enemySails) {
        *exprSp = *exprSp + ((int)*exprSp >> 1);
      }
      *exprSp = *exprSp << 3;
      exprSp[-1] = 8;
      exprSp[-2] = battle->windStrength;
      puVar11 = exprSp + -3;
      *puVar11 = 3;
      *puVar11 = *puVar11 - battle->enemyTurnRate;
      puVar12 = exprSp + -1;
      *puVar12 = *puVar12 - *puVar11 * exprSp[-2];
      iVar6 = SDiv(*puVar12,*exprSp);
      if (0x50 < iVar6) {
        iVar6 = 0x50;
      }
      if (iVar6 < -0x18) {
        iVar6 = -0x18;
      }
      battle->speed = iVar6;
                    /* A5[panelOfs + 0xE] = gSeaPanelLayout.speedY */
                    /* A5[panelOfs + 0xA] = gSeaPanelLayout.enemySpeedX */
      MoveTo(*(short *)(gEngineA5Base + (long)battle->panelOfs + 10),
             *(short *)(gEngineA5Base + (long)battle->panelOfs + 14));
      DrawNumberPaddedReg(battle->speed >> 2,2);
      battle->scratch = battle->enemyHeading;
      if (battle->speed < 0) {
        iVar6 = battle->speed;
        if (iVar6 < 0) {
          iVar6 = -iVar6;
        }
        battle->speed = iVar6;
        battle->scratch = battle->windDir;
      }
      *exprSp = battle->enemyX;
      exprSp[-1] = battle->speed;
      sVar7 = SinMul(battle->scratch,exprSp[-1]);
      battle->enemyX = *exprSp + sVar7;
      *exprSp = battle->enemyY;
      exprSp[-1] = battle->speed;
      sVar7 = CosMulReg(battle->scratch,exprSp[-1]);
      *exprSp = *exprSp - sVar7;
      battle->enemyY = *exprSp;
      uVar9 = battle->enemyHeading + 8U >> 4 & 0xf;
      if (2 < battle->enemyType) {
        uVar9 = uVar9 + 0x30;
      }
      *exprSp = uVar9;
                    /* A5[spriteFrameOfs + 3] = gSpriteFrame[3] (enemy ship) */
      gEngineA5Base[battle->spriteFrameOfs + 3] = (byte)*exprSp;
    }
    *exprSp = battle->enemyX;
    *exprSp = *exprSp - battle->viewX;
    uVar8 = (int)*exprSp >> 5;
    *exprSp = uVar8;
    if (0x138 < (int)uVar8) {
      uVar8 = 0;
    }
    if ((int)uVar8 < 0x20) {
      uVar8 = 0;
    }
    if (uVar8 == 0) {
      SeaBattleRecenterOrEscape(battle,exprSp,gEngineA5Base);
    }
    gSpriteX[3] = *exprSp;
    *exprSp = battle->enemyY;
    *exprSp = *exprSp - battle->viewY;
    uVar8 = (int)*exprSp >> 6;
    *exprSp = uVar8;
    if (0xac < (int)uVar8) {
      uVar8 = 0;
    }
    if ((int)uVar8 < 0x30) {
      uVar8 = 0;
    }
    if (uVar8 == 0) {
      SeaBattleRecenterOrEscape(battle,exprSp,gEngineA5Base);
    }
    gSpriteY[3] = *exprSp;
    if (battle->enemyShotTimer == 0) {
      if (0 < battle->enemyGuns) {
        gSpriteX[5] = 0;
        gSpriteX[7] = 0;
        gSpriteX[0] = 0;
        battle->enemyShotHit = 0;
        if (0 < battle->fort) {
          *exprSp = battle->bearing + 0x3c;
          sVar7 = RandomMod(8);
          battle->enemyHeading = *exprSp + sVar7 & 0xff;
        }
        *exprSp = battle->bearing;
        *exprSp = *exprSp - battle->enemyHeading;
        uVar8 = (ushort)(char)*exprSp;
        if ((int)uVar8 < 0) {
          uVar8 = -uVar8;
        }
        *exprSp = uVar8;
        *exprSp = *exprSp - 0x40;
        uVar8 = *exprSp;
        if ((int)uVar8 < 0) {
          uVar8 = -uVar8;
        }
        *exprSp = uVar8;
        if (((int)*exprSp < 6) && (battle->enemyReload == 0)) {
          battle->enemyShotTimer = -0x30;
          *exprSp = battle->bearing;
          *exprSp = *exprSp - battle->enemyHeading;
          cVar16 = (char)*exprSp;
          cVar15 = -(cVar16 != '\0');
          if ('\0' < cVar16) {
            cVar15 = cVar16 != '\0';
          }
          *exprSp = (int)cVar15 << 6;
          battle->enemyShotDir = *exprSp + battle->enemyHeading;
          battle->enemyShotX = battle->enemyX;
          battle->enemyShotY = battle->enemyY;
          battle->enemyShotRange = 19999;
          *exprSp = 0x90;
          *exprSp = *exprSp + battle->enemyQuality * -8;
          battle->enemyReload = *exprSp;
          battle->queuedSound = SND_CANNON_ENEMY;
        }
      }
    }
    else {
      uVar9 = battle->enemyShotTimer + 0x18;
      if ((long)((ulong)uVar9 << 0x10) < 0) {
        uVar9 = -uVar9;
      }
      *exprSp = uVar9;
      *exprSp = *exprSp - 0x18;
      uVar8 = *exprSp;
      if ((int)uVar8 < 0) {
        uVar8 = -uVar8;
      }
      *exprSp = uVar8;
      battle->scratch = uVar8;
      if ((int)((uint)battle->enemyShotRange >> 7) < (int)*exprSp) {
        battle->scratch = (uint)battle->enemyShotRange >> 7;
      }
      *exprSp = battle->enemyShotX;
      *exprSp = *exprSp - battle->viewX;
      gSpriteX[7] = (int)*exprSp >> 5;
      if (battle->enemyShotHit != 0) {
        gSpriteX[0] = gSpriteX[1];
        gSpriteY[0] = gSpriteY[1];
        gSpriteX[7] = 0;
      }
      *exprSp = battle->enemyShotY;
      *exprSp = *exprSp - battle->viewY;
      uVar8 = (int)*exprSp >> 6;
      if (0xc9 < (int)uVar8) {
        uVar8 = 0;
      }
      if ((int)uVar8 < 0x32) {
        uVar8 = 0;
      }
      *exprSp = uVar8;
      gSpriteX[5] = gSpriteX[7];
      battle->enemyShotScreenY = uVar8;
      gSpriteY[7] = *exprSp;
      *exprSp = gSpriteY[7];
      *exprSp = *exprSp - battle->scratch;
      gSpriteY[5] = *exprSp;
      if (battle->enemyShotTimer < 1) {
        battle->enemyShotTimer = battle->enemyShotTimer + 1;
        *exprSp = battle->enemyShotX;
        exprSp[-1] = 0x80;
        sVar7 = SinMul(battle->enemyShotDir,exprSp[-1]);
        battle->enemyShotX = *exprSp + sVar7;
        *exprSp = battle->enemyShotY;
        exprSp[-1] = 0x80;
        sVar7 = CosMulReg(battle->enemyShotDir,exprSp[-1]);
        *exprSp = *exprSp - sVar7;
        battle->enemyShotY = *exprSp;
        *exprSp = battle->enemyShotX;
        *exprSp = *exprSp - battle->playerX;
        uVar8 = *exprSp;
        if ((int)uVar8 < 0) {
          uVar8 = -uVar8;
        }
        *exprSp = uVar8;
        battle->scratch = uVar8;
        puVar11 = exprSp + -1;
        *puVar11 = battle->enemyShotY;
        *puVar11 = *puVar11 - battle->playerY;
        uVar8 = *puVar11;
        if ((int)uVar8 < 0) {
          uVar8 = -uVar8;
        }
        exprSp[-1] = uVar8;
        exprSp[-2] = uVar8;
        if (battle->scratch < (int)exprSp[-2]) {
          uVar8 = *exprSp;
          *exprSp = exprSp[-1];
          exprSp[-1] = uVar8;
        }
        uVar8 = *exprSp + (exprSp[-1] >> 1);
        *exprSp = uVar8;
        battle->scratch = uVar8;
        if (battle->enemyShotRange < (int)*exprSp) {
          battle->enemyShotTimer = 1;
          *exprSp = battle->enemyShotRange;
          exprSp[-1] = 0x40;
          if ((int)*exprSp < (int)(exprSp[-1] + battle->skill * 0x40)) {
            battle->idleFrames = 0;
            *exprSp = battle->playerDamage;
            exprSp[-1] = battle->enemyGuns << 2;
            uVar9 = SDiv(battle->playerType + 2,exprSp[-1]);
            exprSp[-1] = uVar9;
            if (battle->playerSails < 0) {
              exprSp[-1] = exprSp[-1] >> 1;
            }
            battle->playerDamage = *exprSp + exprSp[-1];
            uVar8 = battle->playerCrew;
            *exprSp = uVar8;
            exprSp[-1] = uVar8;
            exprSp[-1] = battle->enemyGuns * exprSp[-1];
            sVar7 = SDiv(battle->playerType + 3,exprSp[-1]);
            exprSp[-1] = sVar7 << 2;
            sVar7 = RandomMod(0x40);
            *exprSp = *exprSp - (exprSp[-1] + sVar7 >> 6);
            uVar8 = *exprSp;
            if (999 < (int)uVar8) {
              uVar8 = 999;
            }
            if ((int)uVar8 < 1) {
              uVar8 = 1;
            }
            battle->playerCrew = uVar8;
            uVar8 = battle->playerGuns;
            *exprSp = uVar8;
            exprSp[-1] = uVar8 << 2;
            exprSp[-1] = battle->enemyGuns * exprSp[-1];
            uVar8 = SDiv(battle->playerType + 3,exprSp[-1]);
            exprSp[-1] = uVar8;
            sVar7 = RandomMod(0x40);
            *exprSp = *exprSp - (exprSp[-1] + sVar7 >> 6);
            battle->playerGuns = *exprSp;
            SeaBattleDrawStatusNumbers(battle,gEngineA5Base);
            battle->queuedSound = SND_SHIP_HIT;
            battle->enemyShotHit = 1;
          }
          else {
            battle->queuedSound = SND_SHOT_MISS;
          }
          battle->enemyShotRange = 0;
        }
        else {
          battle->enemyShotRange = battle->scratch;
        }
      }
      else {
        uVar9 = battle->enemyShotTimer + 1U & 0xf;
        battle->enemyShotTimer = uVar9;
        if (uVar9 != 0) {
          if (battle->enemyShotHit == 0) {
            uVar8 = (uVar9 >> 2) + 0x16;
            iVar6 = 5;
            gSpriteX[7] = 0;
          }
          else {
            uVar8 = (uVar9 >> 2) + 0x1d;
            iVar6 = 0;
          }
          *exprSp = uVar8;
                    /* A5[spriteFrameOfs + slot] = gSpriteFrame[slot]: 5 = enemy shot splash, 0 =
                       hit on the player */
          gEngineA5Base[iVar6 + battle->spriteFrameOfs] = (byte)*exprSp;
        }
      }
    }
    gSpriteAttr[1] = ATTR_TINT1|ATTR_ATTACH;
    gSpriteAttr[3] = ATTR_TINT2;
    AnimateSprites();
    SeaBattlePlayPendingSound(battle);
    *exprSp = battle->frames;
    if (*exprSp == 4) {
      battle->event = 4;
      battle->playerSails = -1;
    }
    bVar14 = gSamplePlaying;
    bVar14 = gSamplePlaying;
    if (bVar14 == false) {
      do {
        uVar4 = gVblCount;
      } while (uVar4 < lVar3 + 4U);
    }
  } while (battle->event == 0);
  *exprSp = battle->event;
                    /* A5[resultOfs] = gEngineResult = event */
  gEngineA5Base[battle->resultOfs] = (byte)*exprSp;
  *exprSp = battle->playerCrew;
  *exprSp = *exprSp + battle->crewElsewhere;
                    /* A5[partyOfs + 3] = gParty.crew (word) = playerCrew + crewElsewhere (partyOfs
                       = gParty - 1) */
  *(ushort *)(gEngineA5Base + (battle->partyOfs + 3)) = *exprSp;
  *exprSp = battle->playerGuns;
  *exprSp = *exprSp + battle->gunsElsewhere;
                    /* A5[partyOfs + 5] = gParty.cannon = playerGuns + gunsElsewhere (partyOfs =
                       gParty - 1) */
  gEngineA5Base[battle->partyOfs + 5] = (byte)*exprSp;
  *exprSp = battle->playerDamage & 0xf0;
  *exprSp = *exprSp + battle->playerType;
                    /* A5[partyOfs + 0x14] = gParty.ships[0] = playerType + (playerDamage & 0xF0)
                       (partyOfs = gParty - 1) */
  gEngineA5Base[battle->partyOfs + 0x14] = (byte)*exprSp;
  *exprSp = 0xffff;
  battle->dx = -1;
                    /* A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = -1 (default: no
                       other ship picked) */
  gEngineA5Base[battle->moveHistoryOfs] = (byte)*exprSp;
  *exprSp = battle->fort;
  *exprSp = *exprSp + (battle->aiStance & 2U);
  if (*exprSp + (battle->enemyDamage & 0xf0U) == 0) {
    *exprSp = 1;
                    /* A5[partyOfs + 0xF] = gParty.shipCount (partyOfs = gParty - 1) */
    bVar1 = gEngineA5Base[(long)battle->partyOfs + 0xf];
    exprSp[-1] = bVar1 - 1;
    if (0 < (int)(bVar1 - 1)) {
      uVar8 = exprSp[-1];
      for (uVar10 = *exprSp; (int)uVar10 <= (int)uVar8; uVar10 = uVar10 + 1) {
        *exprSp = battle->partyOfs;
                    /* A5[partyOfs + i + 0x14] = gParty.ships[i] (partyOfs = gParty - 1) */
        bVar1 = gEngineA5Base[(long)(int)(*exprSp + uVar10) + 0x14];
        *exprSp = bVar1 & 7;
        battle->scratch = bVar1 & 7;
        if (battle->dx < (int)*exprSp) {
          battle->dx = battle->scratch;
          *exprSp = uVar10;
                    /* A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = i: the other
                       ship (1..shipCount-1) with the highest type (ships[i] & 7); only when fort ==
                       0, aiStance bit 1 clear, enemyDamage < 16 */
          gEngineA5Base[battle->moveHistoryOfs] = (byte)*exprSp;
        }
      }
    }
  }
  SeaBattleStepExit();
  return;
}


// ===== SeaBattlePlayPendingSound @ 0002a91c

/* bsr helper of SeaBattleStep: block in A3 (not on the stack).
   Named: plays the sound queued in block +0x58 unless 0xff
   ---- C version (seaeng.c, C_CODE):
   plays the sound queued in block->queuedSound, unless SND_NONE. */

void SeaBattlePlayPendingSound(SeaBattleBlock *battle)

{
  if (battle->queuedSound != SND_NONE) {
    PlaySound(battle->queuedSound);
  }
  return;
}


// ===== SeaBattleRecenterOrEscape @ 0002a932

/* bsr helper of SeaBattleStep: block in A3, soft stack in A4 (exprSp), engine base in A5 (a5Base);
   none on the stack.
   Named: a ship left the view: either re-centres all coordinates on 16000 or (when distance large)
   ends the battle (state 6) writing back party position/result
   ---- C version (seaeng.c, C_CODE):
   a ship has left the view. In a fort battle after frame 16 that
   ends the battle: event 6, and the result 1 tells SeaBattleStep to write
   back and return (the assembly's jump to SeaBattleStepExit). Otherwise
   every coordinate is moved so that the player is at (16000, 16000), the
   view is centred on the midpoint of the ships (sprite (180, 122)), the
   frame counter goes to the next n * 4 - 1, and the result is 0. */

void SeaBattleRecenterOrEscape(SeaBattleBlock *battle,ushort *exprSp,byte *a5Base)

{
  ushort uVar1;
  byte bVar2;
  ushort uVar3;
  ushort *puVar4;
  uint *puVar5;
  
  if ((battle->fort < 1) || (exprSp[-1] = battle->frames, (int)exprSp[-1] < 0x11)) {
    battle->scratch = 16000;
    puVar4 = exprSp + -1;
    *puVar4 = battle->enemyX;
    *puVar4 = *puVar4 - battle->playerX;
    battle->enemyX = *puVar4 + battle->scratch;
    puVar4 = exprSp + -1;
    *puVar4 = battle->playerShotX;
    *puVar4 = *puVar4 - battle->playerX;
    battle->playerShotX = *puVar4 + battle->scratch;
    puVar4 = exprSp + -1;
    *puVar4 = battle->enemyShotX;
    *puVar4 = *puVar4 - battle->playerX;
    battle->enemyShotX = *puVar4 + battle->scratch;
    battle->playerX = battle->scratch;
    exprSp[-1] = battle->playerX;
    puVar5 = exprSp + -1;
    *puVar5 = exprSp[-1] + battle->enemyX >> 1;
    *puVar5 = *puVar5 + 0xe980;
    battle->viewX = *puVar5;
    puVar4 = exprSp + -1;
    *puVar4 = battle->enemyY;
    *puVar4 = *puVar4 - battle->playerY;
    battle->enemyY = *puVar4 + battle->scratch;
    puVar4 = exprSp + -1;
    *puVar4 = battle->playerShotY;
    *puVar4 = *puVar4 - battle->playerY;
    battle->playerShotY = *puVar4 + battle->scratch;
    puVar4 = exprSp + -1;
    *puVar4 = battle->enemyShotY;
    *puVar4 = *puVar4 - battle->playerY;
    battle->enemyShotY = *puVar4 + battle->scratch;
    battle->playerY = battle->scratch;
    exprSp[-1] = battle->playerY;
    puVar5 = exprSp + -1;
    *puVar5 = exprSp[-1] + battle->enemyY >> 1;
    *puVar5 = *puVar5 + 0xe180;
    battle->viewY = *puVar5;
    battle->frames = battle->frames | 3;
    return;
  }
  battle->event = 6;
  exprSp[-1] = battle->event;
  a5Base[battle->resultOfs] = (byte)exprSp[-1];
  exprSp[-1] = battle->playerCrew;
  exprSp[-1] = exprSp[-1] + battle->crewElsewhere;
  *(ushort *)(a5Base + (battle->partyOfs + 3)) = exprSp[-1];
  exprSp[-1] = battle->playerGuns;
  exprSp[-1] = exprSp[-1] + battle->gunsElsewhere;
  a5Base[battle->partyOfs + 5] = (byte)exprSp[-1];
  exprSp[-1] = battle->playerDamage & 0xf0;
  exprSp[-1] = exprSp[-1] + battle->playerType;
  a5Base[battle->partyOfs + 0x14] = (byte)exprSp[-1];
  exprSp[-1] = 0xffff;
  battle->dx = -1;
  a5Base[battle->moveHistoryOfs] = (byte)exprSp[-1];
  exprSp[-1] = battle->fort;
  exprSp[-1] = exprSp[-1] + (battle->aiStance & 2U);
  if (exprSp[-1] + (battle->enemyDamage & 0xf0U) == 0) {
    exprSp[-1] = 1;
    bVar2 = a5Base[(long)battle->partyOfs + 0xf];
    exprSp[-2] = bVar2 - 1;
    if (0 < (int)(bVar2 - 1)) {
      uVar1 = exprSp[-2];
      for (uVar3 = exprSp[-1]; (int)uVar3 <= (int)uVar1; uVar3 = uVar3 + 1) {
        exprSp[-1] = battle->partyOfs;
        bVar2 = a5Base[(long)(int)(exprSp[-1] + uVar3) + 0x14];
        exprSp[-1] = bVar2 & 7;
        battle->scratch = bVar2 & 7;
        if (battle->dx < (int)exprSp[-1]) {
          battle->dx = battle->scratch;
          exprSp[-1] = uVar3;
          a5Base[battle->moveHistoryOfs] = (byte)exprSp[-1];
        }
      }
    }
  }
  SeaBattleStepExit();
  return;
}


// ===== SeaBattleDrawStatusNumbers @ 0002aa2e

/* bsr helper of SeaBattleStep: block in A3, engine base in A5 (a5Base); neither on the stack.
   Named: draws the four crew/cannon numbers of the status panel, sets state 7
   ---- C version (seaeng.c, C_CODE):
   draws the four numbers of the panel (the player's guns and
   men, the enemy's guns and men) at the places gSeaPanelLayout gives, and
   sets event 7 (SeaBattleStatusMessage then draws the damage). */

void SeaBattleDrawStatusNumbers(SeaBattleBlock *battle,byte *a5Base)

{
  MoveTo(*(short *)(a5Base + battle->panelOfs),*(short *)(a5Base + (long)battle->panelOfs + 12));
  DrawNumberPaddedReg(battle->playerGuns,2);
  MoveTo(*(short *)(a5Base + (long)battle->panelOfs + 2),
         *(short *)(a5Base + (long)battle->panelOfs + 12));
  DrawNumberPaddedReg(battle->playerCrew,3);
  MoveTo(*(short *)(a5Base + (long)battle->panelOfs + 4),
         *(short *)(a5Base + (long)battle->panelOfs + 12));
  DrawNumberPaddedReg(battle->enemyGuns,2);
  MoveTo(*(short *)(a5Base + (long)battle->panelOfs + 6),
         *(short *)(a5Base + (long)battle->panelOfs + 12));
  DrawNumberPaddedReg(battle->enemyCrew,3);
  battle->event = 7;
  return;
}


// ===== InitBattleShips @ 0002aab6

/* bsr helper of SeaBattleStep: block in A3, soft stack in A4 (exprSp), engine base in A5 (a5Base);
   none on the stack.
   Game rules, see analysis/game_rules.md
   ---- C version (seaeng.c, C_CODE):
   frame 0 of a battle. The flagship gets the crew less 8 for each
   other ship (at most (type + 2) * 32) and the cannon (at most a quarter of
   its men and (type + 2) * 4); the rest is crewElsewhere / gunsElsewhere.
   The enemy's guns and men come from its ship record and the town's
   attitude. The player is put at (16000, 16000), the enemy 2000..4999 units
   (4000 for a fort) away in the direction of the town, both heading for
   each other; the mouse is set to the player's heading. */

void InitBattleShips(SeaBattleBlock *battle,ushort *exprSp,byte *a5Base)

{
  byte bVar1;
  uint uVar2;
  int iVar3;
  short sVar4;
  ushort uVar5;
  ushort *puVar6;
  uint *puVar7;
  ushort *puVar8;
  
  battle->playerHeading = 0;
  SetCursorFromHeading(0);
  bVar1 = a5Base[(long)battle->partyOfs + 0x14];
  exprSp[-1] = (uint)bVar1;
  battle->playerType = bVar1 & 7;
  battle->playerDamage = exprSp[-1] & 0xf8;
  puVar6 = exprSp + -1;
  *puVar6 = *(int *)(a5Base + (battle->partyOfs + 3)) + 8;
  *puVar6 = *puVar6 + (uint)a5Base[(long)battle->partyOfs + 0xf] * -8;
  battle->playerCrew = *puVar6;
  uVar5 = (battle->playerType + 2) * 0x20;
  exprSp[-1] = uVar5;
  battle->scratch = uVar5;
  if ((int)exprSp[-1] < battle->playerCrew) {
    battle->playerCrew = battle->scratch;
  }
  puVar6 = exprSp + -1;
  *puVar6 = *(ushort *)(a5Base + (battle->partyOfs + 3));
  *puVar6 = *puVar6 - battle->playerCrew;
  battle->crewElsewhere = *puVar6;
  battle->playerGuns = (uint)a5Base[(long)battle->partyOfs + 5];
  uVar2 = (uint)battle->playerCrew >> 2;
  exprSp[-1] = uVar2;
  battle->scratch = uVar2;
  if ((int)exprSp[-1] < battle->playerGuns) {
    battle->playerGuns = battle->scratch;
  }
  uVar5 = (battle->playerType + 2) * 4;
  exprSp[-1] = uVar5;
  battle->scratch = uVar5;
  if ((int)exprSp[-1] < battle->playerGuns) {
    battle->playerGuns = battle->scratch;
  }
  puVar7 = exprSp + -1;
  *puVar7 = (uint)a5Base[(long)battle->partyOfs + 5];
  *puVar7 = *puVar7 - battle->playerGuns;
  battle->gunsElsewhere = *puVar7;
  iVar3 = ((int)(char)a5Base[(long)battle->partyOfs + 0x11] >> 1) + 4;
  if (0x10 < iVar3) {
    iVar3 = 0x10;
  }
  if (iVar3 < 0) {
    iVar3 = 0;
  }
  battle->playerQuality = iVar3;
  uVar2 = (uint)(char)a5Base[(long)battle->cityOfs + 9];
  if ((int)uVar2 < 0) {
    uVar2 = -uVar2;
  }
  exprSp[-1] = uVar2 & 0xfe;
  exprSp[-2] = uVar2 & 0xfe;
  battle->enemyGuns = exprSp[-2] + (uint)a5Base[(long)battle->enemyShipOfs + 3];
  battle->enemyCrew = (exprSp[-1] + (uint)a5Base[(long)battle->enemyShipOfs + 2]) * 4;
  battle->enemyType = (uint)a5Base[battle->enemyShipOfs];
  battle->enemyQuality = (uint)a5Base[(long)battle->enemyShipOfs + 4];
  puVar6 = exprSp + -1;
  *puVar6 = 3;
  *puVar6 = *puVar6 - (battle->playerType + 2U >> 2);
  battle->playerTurnRate = *puVar6;
  puVar6 = exprSp + -1;
  *puVar6 = 3;
  *puVar6 = *puVar6 - (battle->enemyType + 2U >> 2);
  battle->enemyTurnRate = *puVar6;
  battle->playerSails = -1;
  uVar5 = battle->partyOfs + 1;
  puVar6 = exprSp + -1;
  *puVar6 = uVar5;
  battle->playerX = (uint)a5Base[(int)uVar5] << 8;
  *puVar6 = *puVar6 + 1;
  battle->playerY = (uint)a5Base[(int)*puVar6] << 7;
  uVar5 = battle->cityOfs + 1;
  puVar6 = exprSp + -1;
  *puVar6 = uVar5;
  battle->enemyX = (uint)a5Base[(int)uVar5] << 8;
  *puVar6 = *puVar6 + 1;
  battle->enemyY = (uint)a5Base[(int)*puVar6] << 7;
  puVar6 = exprSp + -1;
  *puVar6 = battle->enemyX;
  *puVar6 = *puVar6 - battle->playerX;
  puVar8 = exprSp + -2;
  *puVar8 = battle->playerY;
  *puVar8 = *puVar8 - battle->enemyY;
  sVar4 = Atan2(*puVar6,*puVar8);
  battle->bearing = sVar4 >> 1;
  exprSp[-1] = 16000;
  battle->playerX = 16000;
  battle->playerY = exprSp[-1];
  uVar5 = RandomMod(3000);
  exprSp[-1] = uVar5;
  battle->range = exprSp[-1] + 2000;
  if (0 < battle->fort) {
    battle->range = 4000;
    exprSp[-1] = 0x24;
    a5Base[battle->spriteFrameOfs + 3] = (byte)exprSp[-1];
  }
  exprSp[-1] = battle->playerX;
  exprSp[-2] = battle->range;
  sVar4 = SinMul(battle->bearing,exprSp[-2]);
  battle->enemyX = exprSp[-1] + sVar4;
  puVar6 = exprSp + -1;
  *puVar6 = battle->playerY;
  exprSp[-2] = battle->range;
  sVar4 = CosMulReg(battle->bearing,exprSp[-2]);
  *puVar6 = *puVar6 - sVar4;
  battle->enemyY = *puVar6;
  uVar2 = battle->bearing & 0xf0;
  puVar7 = exprSp + -1;
  *puVar7 = uVar2;
  battle->playerHeading = uVar2;
  *puVar7 = *puVar7 + 0x80;
  battle->enemyTargetHeading = *puVar7;
  battle->enemyHeading = *puVar7;
  puVar6 = exprSp + -1;
  *puVar6 = battle->playerX;
  *puVar6 = *puVar6 + 0xec00;
  battle->viewX = *puVar6;
  puVar6 = exprSp + -1;
  *puVar6 = battle->playerY;
  *puVar6 = *puVar6 + 0xda00;
  battle->viewY = *puVar6;
  SetCursorFromHeading(battle->playerHeading);
  return;
}


// ===== SeaBattleStepExit @ 0002adb0

/* Shared exit of SeaBattleStep (0x298BE): restores SP from the engine frame (fp-4), pops
   d6-d7/a3-a5 and returns from it. Nested code jumps (bra) or calls (jsr) here to abort the current
   step, like a longjmp. */

void SeaBattleStepExit(void)

{
  return;
}


// ===== MapVoyageEngine @ 0002adbc

/* Map-sailing engine on block (kept in A3; A5 = 0x37D1C engine base, A4 = soft stack at fp-4). Runs
   until the voyage ends; leaves via MapVoyageEngineExit.
   Game rules, see analysis/game_rules.md
   A5 offset fields (A5 = gEngineA5Base 0x37D1C; ofs = &global - A5):
     mainOfs2 +0x9E (0x2788, SailVoyage) -> gMainTables.speed[maxShipType][sector] (+type*16)
     spriteFrameOfs +0x84 (0x6772) -> gSpriteFrame[8]: 4 ship / walker, 6 marker (0x2E/0x2F, 0x3C)
     moveHistoryOfs +0x86 (0x680E) -> gMoveHistory_gLandUnits: byte 0 ship index; +(i+1)*0x18 storm
   records (stormRecOfs)
     resultOfs +0x8A (0x6CA0) -> gEngineResult: byte = eventCode; words +0/+2 = view h/v * 2 for
   BuildMapView
     partyOfs +0x94 (0x2F3) -> gParty - 1: +1 x, +2 y, +3 crew, +0xF shipCount, +0x14 ships[]; +
   i*0x1C = gOtherParties[i-1]
     cityOfs +0x2E (gCurrentCity - A5, then the nearest gCities record) -> City: +1 x, +2 y
     tileMapOfs +0x52 (0x688E, SailVoyage) -> gScreenTiles[25][40]
   ---- C version (mapeng.c, C_CODE):
   Map-sailing engine on block (gVoyageState), one frame per 3 VBLs at
   least, until an event, a town or the fire button ends the voyage; the
   event code (VOYAGE_...) is left in gEngineResult.  Game rules: see
   analysis/game_rules.md and mwc_library.md (gVoyageState, storms, speed,
   going ashore). */

void MapVoyageEngine(VoyageState *block)

{
  long lVar1;
  long lVar2;
  ulong uVar3;
  char cVar4;
  Point PVar5;
  char cVar14;
  char cVar15;
  short sVar6;
  uint uVar7;
  byte bVar16;
  int iVar8;
  ushort uVar9;
  Terrain TVar10;
  uint uVar11;
  int iVar12;
  short sVar13;
  uint uVar17;
  undefined4 unaff_D6;
  int iVar18;
  byte *pbVar19;
  byte *pbVar20;
  bool bVar21;
  byte abStackY_e8 [128];
  ushort expr3;
  ushort exprNext;
  ushort exprTop;
  byte *savedSp;
  
  savedSp = abStackY_e8 + 0x84;
  do {
                    /* [C_CODE mapeng.c] a new or resumed voyage */
    if ((block->initState & 0xfe) == RESUME_NEW) {
      block->noiseLevel = 0xfc;
      block->frames = block->frames | 0x3f;
      MapEngineInitPosition(block,(ushort *)&savedSp,gEngineA5Base);
      if (0 < block->arrivedByShip) {
        block->onLand = 1;
      }
      block->arrivedByShip = 0;
    }
    block->frames = block->frames + 1;
    block->eventCode = VOYAGE_MENU;
    block->prevFineX = block->fineX;
    block->prevFineY = block->fineY;
    lVar2 = gVblCount;
    if (block->onLand == 0) {
      block->shipFineX = block->fineX;
      block->shipFineY = block->fineY;
      if (block->steerLockFrames == 0) {
        PVar5 = GetSteeringInput(STEER_MODE_HEADING,block->heading);
        exprNext = PVar5.h << 4;
        if (block->skill == 0) {
          exprNext = (int)exprNext >> 1;
        }
        if ((block->frames & 1U) != 0) {
          exprNext = 0;
        }
        block->heading = exprNext + block->heading & 0xff;
      }
      else {
        block->steerLockFrames = block->steerLockFrames + -1;
      }
                    /* [C_CODE mapeng.c] the target speed from the sail table of the largest ship
                       type */
                    /* A5[mainOfs2 + maxShipType * 16 + sector] =
                       gMainTables.speed[maxShipType][sector], sector = ((heading + 8 - windDir) >>
                       4) & 0xF */
      iVar18 = (int)(char)gEngineA5Base
                          [(int)(((uint)((block->heading + 8) - block->windDir) >> 4 & 0xf) +
                                 block->mainOfs2 + block->maxShipType * 0x10)] +
               (5U - block->skill >> 1);
      exprTop = iVar18 * 3;
      if (block->nearestStormDist < 700) {
        exprTop = iVar18 * 6;
      }
      if (block->nearestStormDist < block->skill * 0x40) {
                    /* Inside a storm (nearestStormDist < skill * 64): every 32 frames scratch = 6 -
                       a dead store,
                       scratch is set to 0 at 0x2B09E before anything reads it. Every other frame
                       heading += 0x10 towards windDir. */
        if ((block->frames + 0xcU & 0x1f) == 0) {
          block->scratch = 6;
        }
        if ((block->frames & 1U) == 0) {
          cVar4 = (char)block->heading;
          cVar15 = (char)block->windDir;
          cVar14 = -(cVar15 != cVar4);
          if ('\0' < (char)(cVar15 - cVar4)) {
            cVar14 = cVar15 != cVar4;
          }
          exprNext = cVar14 * 0x10;
          block->heading = exprNext + block->heading;
          SetCursorFromHeading(block->heading);
        }
        exprTop = (int)exprTop >> 1;
      }
                    /* [C_CODE mapeng.c] the speed eases 2 towards the target; move */
      uVar9 = block->speed;
      cVar15 = -(exprTop != uVar9);
      if (0 < (int)(exprTop - uVar9)) {
        cVar15 = exprTop != uVar9;
      }
      block->speed = cVar15 * 2 + block->speed;
      exprTop = block->fineX;
      exprNext = block->speed >> 1;
      sVar6 = SinMul(block->heading & 0xf0,exprNext);
      block->fineX = exprTop + sVar6;
      exprTop = block->fineY;
      exprNext = block->speed >> 1;
      sVar6 = CosMulReg(block->heading & 0xf0,exprNext);
      block->fineY = exprTop - sVar6;
    }
    else {
                    /* [C_CODE mapeng.c] ashore: walk 2 per step, the walking sprite blinks */
      PVar5 = GetSteeringInput(STEER_MODE_ZONE,(short)((ulong)unaff_D6 >> 0x10));
      block->walkDx = PVar5.h;
      block->fineX = PVar5.h * 2 + block->fineX;
      block->walkDy = PVar5.v;
      block->fineY = PVar5.v * 2 + block->fineY;
                    /* A5[spriteFrameOfs + 6] = gSpriteFrame[6] = 0x2E / 0x2F (blinks with frames)
                        */
      gEngineA5Base[block->spriteFrameOfs + 6] = ((byte)(block->frames >> 1) & 1) + 0x2e;
    }
                    /* [C_CODE mapeng.c] clamp the fine position to the map (x keeps its low bit) */
    uVar7 = (uint)block->fineX >> 1;
    if (0x4f2c < uVar7) {
      uVar7 = 0x4f2c;
    }
    if (uVar7 < 0xc2) {
      uVar7 = 0xc2;
    }
    block->fineX = (block->fineX & 1U) + uVar7 * 2;
    iVar18 = block->fineY;
    if (0x6318 < iVar18) {
      iVar18 = 0x6318;
    }
    if (iVar18 < 0xd2) {
      iVar18 = 0xd2;
    }
    block->fineY = iVar18;
    bVar16 = (byte)((uint)block->heading >> 4) & 0xf;
    if (2 < block->maxShipType) {
      bVar16 = bVar16 + 0x30;
    }
                    /* A5[spriteFrameOfs + 4] = gSpriteFrame[4] (party sprite; +0x30 when
                       maxShipType > 2) */
    gEngineA5Base[block->spriteFrameOfs + 4] = bVar16;
                    /* [C_CODE mapeng.c] near an edge of the view? */
    block->scratch = 0;
    iVar18 = ((uint)block->fineX >> 3) - block->viewX;
    if (0x10e < iVar18) {
      iVar18 = 0;
    }
    if (iVar18 < 0x30) {
      iVar18 = 0;
    }
    if (iVar18 == 0) {
      block->scratch = 1;
    }
    iVar18 = ((uint)block->fineY >> 3) - block->viewY;
    if (0xad < iVar18) {
      iVar18 = 0;
    }
    if (iVar18 < 0x1a) {
      iVar18 = 0;
    }
    if (iVar18 == 0) {
      block->scratch = 1;
    }
    if (0 < block->scratch) {
                    /* [C_CODE mapeng.c] scroll: centre the view, 48 / 32 ahead when heading across
                        */
      exprTop = ((uint)block->fineX >> 3) - 0xa0;
      iVar8 = (int)(char)block->heading;
      iVar18 = iVar8;
      if (iVar8 < 0) {
        iVar18 = -iVar8;
      }
      if (0x60 < iVar18) {
        iVar18 = 0;
      }
      if (iVar18 < 0x20) {
        iVar18 = 0;
      }
      if (0 < iVar18) {
        cVar15 = -(iVar8 != 0);
        if (0 < iVar8) {
          cVar15 = iVar8 != 0;
        }
        exprTop = exprTop + cVar15 * 0x30;
      }
      iVar18 = (int)exprTop >> 5;
      if (0x96 < iVar18) {
        iVar18 = 0x96;
      }
      if (iVar18 < 0) {
        iVar18 = 0;
      }
      block->viewX = iVar18 << 5;
                    /* A5[resultOfs] word = gEngineResult+0 = viewX * 2 (map view h;
                       gEngineResult+0..3 used as a Point here) */
      *(int *)(gEngineA5Base + block->resultOfs) = iVar18 << 6;
      exprTop = ((uint)block->fineY >> 3) - 0x60;
      exprNext = (ushort)(char)((char)block->heading + -0x40);
      uVar9 = exprNext;
      if ((int)exprNext < 0) {
        uVar9 = -exprNext;
      }
      if (0x60 < (int)uVar9) {
        uVar9 = 0;
      }
      if ((int)uVar9 < 0x20) {
        uVar9 = 0;
      }
      if (0 < (int)uVar9) {
        cVar15 = -(exprNext != 0);
        if (0 < (int)exprNext) {
          cVar15 = exprNext != 0;
        }
        exprNext = (ushort)cVar15;
        exprTop = exprTop + exprNext * 0x20;
      }
      iVar18 = (int)exprTop >> 4;
      if (0xbc < iVar18) {
        iVar18 = 0xbc;
      }
      if (iVar18 < 0) {
        iVar18 = 0;
      }
      block->viewY = iVar18 << 4;
      exprTop = iVar18 << 5;
                    /* A5[resultOfs + 2] word = gEngineResult+2 = viewY * 2 (map view v) */
      *(ushort *)(gEngineA5Base + (block->resultOfs + 2)) = exprTop;
      EraseSprites();
                    /* A5[resultOfs] long = gEngineResult+0..3 (Point view h, v) -> BuildMapView */
      BuildMapView((ushort)((ulong)*(undefined4 *)(gEngineA5Base + block->resultOfs) >> 0x10),
                   (ushort)*(undefined4 *)(gEngineA5Base + block->resultOfs));
      DrawScreenTiles(0xffff);
      CopyScreenToOffscreen();
      InitSeaSparkles(0x18);
    }
                    /* [C_CODE mapeng.c] the sprites of the ship and the party */
    if (block->onLand < 1) {
      exprTop = block->fineX;
      exprNext = block->fineY;
      MapToScreenCoords(block,&exprNext);
      gSpriteX[4] = exprNext;
      gSpriteY[4] = exprTop;
      gSpriteY[6] = 0;
      gSpriteAttr[4] = gSpriteAttr[4] | (ATTR_TINT1|ATTR_ATTACH);
    }
    else {
      exprTop = block->shipFineX;
      exprNext = block->shipFineY;
      MapToScreenCoords(block,&exprNext);
      gSpriteX[4] = exprNext;
      gSpriteY[4] = exprTop;
      exprTop = block->fineX;
      exprNext = block->fineY;
      MapToScreenCoords(block,&exprNext);
      gSpriteX[6] = exprNext;
      gSpriteY[6] = exprTop;
      gSpriteAttr[6] = 0x10;
      gSpriteAttr[4] = ATTR_TINT1;
    }
                    /* [C_CODE mapeng.c] the terrain under the party; a town ends the voyage */
    block->mapX = (uint)block->fineX >> 8;
    block->mapY = (uint)block->fineY >> 7;
    TVar10 = GetTerrain(block->mapX,block->mapY);
    block->scratch = TVar10;
    MapFindPartyAtPosition(block,gEngineA5Base);
    if (block->scratch == 0) {
      if (0 < block->leftTownTile) {
        block->eventCode = VOYAGE_END;
        block->leftTownTile = 0;
        if (block->onLand == 0) {
          block->arrivedByShip = 1;
          block->shipFineX = block->prevFineX;
          block->shipFineY = block->prevFineY;
        }
        MapEngineNearestTown(block);
LAB_0002ba18:
        exprTop = block->eventCode;
                    /* A5[resultOfs] = gEngineResult = eventCode */
        gEngineA5Base[block->resultOfs] = (byte)exprTop;
                    /* WARNING: Subroutine does not return */
        MapVoyageEngineExit();
      }
    }
    else {
      block->leftTownTile = 1;
    }
                    /* [C_CODE mapeng.c] going ashore or back on board */
    exprTop = block->scratch & 1U ^ 1;
    exprNext = exprTop;
    if (block->onLand != exprTop) {
      block->frames = block->frames | 0x1f;
      if (block->onLand == 0) {
        exprNext = 0x3c;
                    /* A5[spriteFrameOfs + 6] = gSpriteFrame[6] = 0x3C */
        gEngineA5Base[block->spriteFrameOfs + 6] = 0x3c;
        (block->mouseCenter).h = 160;
        (block->mouseCenter).v = 100;
        GlobalToLocal(&block->mouseCenter);
        SetMousePosition(&block->mouseCenter);
        gSteerDir = 0;
      }
      else {
                    /* [C_CODE mapeng.c] into the sea: on board if near the ship, else stay */
        iVar18 = block->fineX - block->shipFineX;
        if (iVar18 < 0) {
          iVar18 = -iVar18;
        }
        iVar8 = block->fineY - block->shipFineY;
        if (iVar8 < 0) {
          iVar8 = -iVar8;
        }
        exprNext = iVar18 + iVar8;
        if ((int)exprNext < 0x82) {
          exprNext = block->walkDy * 0x40 + 0x40;
          if (block->walkDx < 0) {
            exprNext = -exprNext;
          }
          block->heading = exprNext;
          SetCursorFromHeading(block->heading);
          block->speed = 0;
          block->steerLockFrames = 6;
        }
        else {
          block->fineX = block->prevFineX;
          block->fineY = block->prevFineY;
          exprTop = 1;
        }
      }
    }
    block->onLand = exprTop;
    if ((block->onLand == 0) &&
       (uVar7 = RandomMod(0x100), (uVar7 & (block->scratch << 3 | 7U)) == 0)) {
      block->scratch = 5 - ((uint)block->scratch >> 1);
    }
                    /* [C_CODE mapeng.c] every 128 frames the wind turns towards 0x90..0xF0 */
    if ((block->frames & 0x7fU) == 0) {
      exprTop = block->windDir;
      sVar6 = RandomMod(7);
      exprNext = (sVar6 - ((uint)block->windDir >> 4)) + 10;
      block->windDir = exprTop + ((int)exprNext >> 1) * 0x10 & 0xff;
    }
                    /* [C_CODE mapeng.c] every 128 frames the nearest town: alert, sail ho, crew
                       check */
    if ((block->frames + 4U & 0x7f) == 0) {
      exprTop = block->cityOfs;
      MapEngineNearestTown(block);
      if (block->cityOfs != exprTop) {
        block->townAlert = 0;
      }
      if (block->onLand == 0) {
                    /* A5[cityOfs + 1] = gCities[n].x (nearest town; cityOfs = &gCities[n] - A5) */
        iVar18 = (uint)gEngineA5Base[(long)block->cityOfs + 1] - block->mapX;
        if (iVar18 < 0) {
          iVar18 = -iVar18;
        }
                    /* A5[cityOfs + 2] = gCities[n].y (nearest town) */
        iVar8 = (uint)gEngineA5Base[(long)block->cityOfs + 2] - block->mapY;
        if (iVar8 < 0) {
          iVar8 = -iVar8;
        }
        block->nearestTownDist = iVar18 + iVar8;
        uVar7 = block->townAlert;
        exprNext = block->nearestTownDist;
        if ((int)exprNext < 8) {
          exprNext = (block->townAlert + 8) - block->nearestTownDist;
          block->townAlert = exprNext;
        }
        exprTop = (iVar18 + iVar8 + (uVar7 >> 2)) - 4;
        uVar9 = exprTop;
        if ((int)exprTop < 0) {
          uVar9 = -exprTop;
        }
        sVar6 = RandomMod(uVar9);
        if (sVar6 == 0) {
          block->eventCode = VOYAGE_SAIL_HO;
        }
                    /* A5[partyOfs + 3] = gParty.crew (word) (partyOfs = gParty - 1) */
                    /* A5[partyOfs + 0xF] = gParty.shipCount (partyOfs = gParty - 1) */
        if (*(int *)(gEngineA5Base + (block->partyOfs + 3)) <
            (int)((uint)gEngineA5Base[(long)block->partyOfs + 0xf] * 8)) {
          block->eventCode = VOYAGE_NONE;
        }
      }
    }
                    /* [C_CODE mapeng.c] every 64 frames each party eats; warn about the food,
                       starve the others */
    if ((block->frames + 2U & 0x3f) == 0) {
      iVar18 = 3;
      do {
                    /* A0 = A5 + partyOfs + i * 0x1C = (party i) - 1: i 0 = gParty, 1..3 =
                       gOtherParties[i - 1]; (0xF,A0) shipCount, (3,A0) crew, (9,A0):(0xD,A0) =
                       foodTons:foodFrac */
        lVar1 = (long)(block->partyOfs + iVar18 * 0x1c);
        if ((gEngineA5Base[lVar1 + 0xf] != 0) && (*(int *)(gEngineA5Base + lVar1 + 3) != 0)) {
          uVar7 = CONCAT11(gEngineA5Base[lVar1 + 9],gEngineA5Base[lVar1 + 0xd]) -
                  *(uint *)(gEngineA5Base + lVar1 + 3);
          if (CONCAT11(gEngineA5Base[lVar1 + 9],gEngineA5Base[lVar1 + 0xd]) <
              *(uint *)(gEngineA5Base + lVar1 + 3)) {
            uVar7 = 0;
          }
          gEngineA5Base[lVar1 + 0xd] = (byte)uVar7;
          gEngineA5Base[lVar1 + 9] = (byte)(uVar7 >> 8);
          uVar11 = *(uint *)(gEngineA5Base + lVar1 + 3);
          uVar17 = (uint)((ulong)uVar7 / (ulong)uVar11);
          if (iVar18 == 0) {
            block->foodDays = uVar17;
            if ((uVar17 < 0x15) && (((ulong)uVar7 / (ulong)uVar11 & 3) == 0)) {
              block->eventCode = VOYAGE_FOOD;
            }
          }
          else if (uVar17 == 0) {
            gEngineA5Base[lVar1 + 0xf] = 0;
            (gEngineA5Base + lVar1 + 3)[0] = 0;
            (gEngineA5Base + lVar1 + 3)[1] = 0;
            *(undefined2 *)((long)gSpriteX + (long)((iVar18 * -2 + 9) * 2)) = 0;
          }
        }
        iVar18 = iVar18 + -1;
      } while (iVar18 != -1);
    }
                    /* [C_CODE mapeng.c] every 16 frames at sea a reef under the ship (tile 0x5E /
                       0x5F) */
    if ((block->onLand == 0) && ((block->frames + 1U & 0xf) == 0)) {
      uVar7 = ((uint)block->fineX >> 3) - block->viewX;
      if (0x168 < (int)uVar7) {
        uVar7 = 0;
      }
      if ((int)uVar7 < 0) {
        uVar7 = 0;
      }
      uVar11 = ((uint)block->fineY >> 3) - block->viewY;
      if (0xff < (int)uVar11) {
        uVar11 = 0;
      }
      if ((int)uVar11 < 0) {
        uVar11 = 0;
      }
      exprNext = uVar11 >> 3;
                    /* A5[tileMapOfs + row * 40 + col] = gScreenTiles[row][col] */
      if (((gEngineA5Base[(int)((uVar7 >> 3) + exprNext * 0x28 + block->tileMapOfs)] & 0xfe) == 0x5e
          ) && (1 < block->maxShipType)) {
        block->eventCode = VOYAGE_REEF;
                    /* A5[partyOfs + 0xF] = gParty.shipCount (partyOfs = gParty - 1) */
        bVar16 = gEngineA5Base[(long)block->partyOfs + 0xf];
        for (iVar18 = 0; iVar18 <= (int)(bVar16 - 1); iVar18 = iVar18 + 1) {
                    /* A5[partyOfs + i + 0x14] = gParty.ships[i] (partyOfs = gParty - 1) */
          if (1 < (gEngineA5Base[(long)(block->partyOfs + iVar18) + 0x14] & 7)) {
                    /* A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = i: the last ship
                       with type (ships[i] & 7) > 1 (VOYAGE_REEF) */
            gEngineA5Base[block->moveHistoryOfs] = (byte)iVar18;
          }
        }
      }
    }
                    /* [C_CODE mapeng.c] the storms, records 1.. of the table at moveHistoryOfs */
    block->nearestStormDist = 9999;
    exprTop = 0;
    sVar6 = block->windStrength;
    for (iVar18 = 0; iVar18 <= sVar6; iVar18 = iVar18 + 1) {
      iVar8 = block->moveHistoryOfs + (iVar18 + 1) * 0x18;
      block->stormRecOfs = iVar8;
                    /* A0 = A5 + stormRecOfs, stormRecOfs = moveHistoryOfs + (i + 1) * 0x18: storm
                       record i in the gMoveHistory_gLandUnits buffer (read into block->stormX..) */
      iVar12 = 5;
      pbVar19 = gEngineA5Base + iVar8;
      pbVar20 = (byte *)&block->stormX;
      do {
        *(undefined4 *)pbVar20 = *(undefined4 *)pbVar19;
        iVar12 = iVar12 + -1;
        pbVar19 = pbVar19 + 4;
        pbVar20 = pbVar20 + 4;
      } while (iVar12 != -1);
      block->scratch = (iVar18 * 4 + 6) * 2;
      exprTop = block->stormX;
      exprNext = block->scratch;
      sVar13 = SinMul(block->windDir,exprNext);
      block->stormX = exprTop + (sVar13 >> 1);
      exprTop = block->stormY;
      exprNext = block->scratch;
      sVar13 = CosMulReg(block->windDir,exprNext);
      block->stormY = exprTop - (sVar13 >> 1);
      block->scratch = 0;
      iVar8 = (((uint)block->stormY >> 3) - block->viewY) + 0x22;
      iVar12 = iVar8;
      if (0xff < iVar8) {
        iVar12 = 0;
      }
      if (iVar12 < 0) {
        iVar12 = 0;
      }
      if (iVar12 == 0) {
        block->scratch = 1;
      }
      *(int *)((long)gSpriteY + (long)(iVar18 * 2)) = iVar8;
      exprTop = (((uint)block->stormX >> 3) - block->viewX) + 8;
      uVar9 = exprTop;
      if (0x15e < (int)exprTop) {
        uVar9 = 0;
      }
      if ((int)uVar9 < 0) {
        uVar9 = 0;
      }
      if (uVar9 == 0) {
        block->scratch = 1;
        *(undefined2 *)((long)gSpriteY + (long)(iVar18 * 2)) = 0;
        exprTop = 0x150;
      }
      *(ushort *)((long)gSpriteX + (long)(iVar18 * 2)) = exprTop;
      iVar8 = block->fineX - block->stormX;
      if (iVar8 < 0) {
        iVar8 = -iVar8;
      }
      block->stormDx = iVar8;
      iVar8 = block->fineY - block->stormY;
      if (iVar8 < 0) {
        iVar8 = -iVar8;
      }
      block->stormDy = iVar8;
      exprNext = block->stormDy;
      exprTop = block->stormDx;
      if (block->stormDx < block->stormDy) {
        exprNext = block->stormDx;
        exprTop = block->stormDy;
      }
      block->stormDist = exprTop + (exprNext >> 1);
      if (0 < block->scratch) {
        *(undefined2 *)((long)gSpriteX + (long)(iVar18 * 2)) = 0x150;
        *(undefined2 *)((long)gSpriteY + (long)(iVar18 * 2)) = 0;
        exprTop = block->windDir;
        sVar13 = RandomMod(0x40);
        block->stormRespawnAngle = (exprTop - sVar13) + 0x20;
        exprTop = 0xe6;
        sVar13 = SinMul(block->stormRespawnAngle,0xe6);
        iVar8 = sVar13 + 0xa8;
        if (0x15c < iVar8) {
          iVar8 = 0x15c;
        }
        if (iVar8 < 2) {
          iVar8 = 2;
        }
        block->stormX = ((block->viewX + 160) - (iVar8 + -168)) * 8;
        exprTop = 0xa0;
        sVar13 = CosMulReg(block->stormRespawnAngle,0xa0);
        iVar8 = sVar13 + 0x86;
        if (0xfd < iVar8) {
          iVar8 = 0xfd;
        }
        if (iVar8 < 2) {
          iVar8 = 2;
        }
        block->stormY = (iVar8 + block->viewY + -34) * 8;
      }
      exprTop = block->stormDist;
      if ((int)exprTop < block->nearestStormDist) {
        block->nearestStormDist = block->stormDist;
      }
                    /* A0 = A5 + stormRecOfs: storm record in the gMoveHistory_gLandUnits buffer
                       (written back from block->stormX..) */
      iVar8 = 5;
      pbVar19 = gEngineA5Base + block->stormRecOfs;
      pbVar20 = (byte *)&block->stormX;
      do {
        *(undefined4 *)pbVar19 = *(undefined4 *)pbVar20;
        iVar8 = iVar8 + -1;
        pbVar19 = pbVar19 + 4;
        pbVar20 = pbVar20 + 4;
      } while (iVar8 != -1);
    }
                    /* [C_CODE mapeng.c] the sea noise follows the nearest storm, fades out ashore
                        */
    uVar7 = (uint)block->nearestStormDist >> 2;
    if (0xfc < uVar7) {
      uVar7 = 0xfc;
    }
    if (block->onLand == 0) {
      iVar18 = block->noiseLevel;
      if ((int)uVar7 < iVar18) {
        if ((int)uVar7 < (int)(iVar18 - 6U)) {
          uVar7 = iVar18 - 6U;
        }
      }
      else if ((int)(iVar18 + 6U) < (int)uVar7) {
        uVar7 = iVar18 + 6U;
      }
    }
    else {
      if (block->noiseLevel < 0xf8) {
        uVar11 = block->noiseLevel + 4;
      }
      else {
        uVar11 = 0xf8;
      }
      if ((int)uVar7 < (int)uVar11) {
        uVar7 = uVar11;
      }
    }
    if (0xfc < (int)uVar7) {
      uVar7 = 0xfc;
    }
    if ((int)uVar7 < 0) {
      uVar7 = 0;
    }
    block->noiseLevel = uVar7;
    PlayNoiseBurst(uVar7);
                    /* A5[partyOfs + 1] = gParty.x = mapX (partyOfs = gParty - 1) */
    gEngineA5Base[block->partyOfs + 1] = (byte)block->mapX;
    exprTop = block->mapY;
                    /* A5[partyOfs + 2] = gParty.y = mapY (partyOfs = gParty - 1) */
    gEngineA5Base[block->partyOfs + 2] = (byte)exprTop;
    if (block->viewY != 0 || block->viewX != 0) {
      if (block->onLand < 1) {
        gSpriteAttr[4] = gSpriteAttr[4] | ATTR_ATTACH;
      }
      else {
        gSpriteAttr[6] = gSpriteAttr[6] | 0x10;
      }
      MapPlaceOtherParties(block,(ushort *)&savedSp,gEngineA5Base);
      AnimateSprites();
    }
    bVar21 = true;
    IsFireButton();
    if ((!bVar21) || (block->eventCode != VOYAGE_MENU)) goto LAB_0002ba18;
    do {
      uVar3 = gVblCount;
    } while (uVar3 < lVar2 + 3U);
  } while( true );
}


// ===== MapEngineInitPosition @ 0002ba2c

/* bsr helper of MapVoyageEngine: block in A3, soft stack in A4 (exprSp), engine base in A5
   (a5Base); none on the stack.
   Named: map-sailing start: sets fine position from gParty x/y, cursor heading, clears other-party
   sprites
   ---- C version (mapeng.c, C_CODE):
   Voyage start: for a new voyage (initState 0) the fine position from
   gParty's map point, heading 0x40 with the mouse put there, wind 0xC0.
   Then frames to frames & 63, maxShipType = the largest type of the fleet,
   the storm cloud frames into sprite slots 0-3, initState 2,
   nearestStormDist 999, and the storm sprites cleared. */

void MapEngineInitPosition(VoyageState *block,ushort *exprSp,byte *a5Base)

{
  byte bVar1;
  byte bVar2;
  ushort uVar3;
  int iVar4;
  
  if (block->initState == RESUME_NEW) {
    block->fineX = (uint)a5Base[(long)block->partyOfs + 1] * 256 + 128;
    block->fineY = (uint)a5Base[(long)block->partyOfs + 2] * 128 + 64;
    block->heading = 0x40;
    SetCursorFromHeading(0x40);
    block->windDir = 0xc0;
  }
  block->frames = block->frames & 0x3f;
  block->maxShipType = 0;
  exprSp[-1] = 1;
  bVar1 = a5Base[(long)block->partyOfs + 0xf];
  for (uVar3 = exprSp[-1]; (int)uVar3 <= (int)(uint)bVar1; uVar3 = uVar3 + 1) {
    exprSp[-1] = block->partyOfs;
    bVar2 = a5Base[(long)(int)(exprSp[-1] + uVar3) + 0x13];
    exprSp[-1] = bVar2 & 7;
    block->scratch = bVar2 & 7;
    if (block->maxShipType < (int)exprSp[-1]) {
      block->maxShipType = block->scratch;
    }
  }
  for (iVar4 = 0; iVar4 < 4; iVar4 = iVar4 + 1) {
    exprSp[-1] = 0x25;
    exprSp[-1] = exprSp[-1] + iVar4;
    exprSp[-2] = block->spriteFrameOfs;
    a5Base[(int)(exprSp[-2] + iVar4)] = (byte)exprSp[-1];
  }
  block->initState = RESUME_UNDER_WAY;
  block->nearestStormDist = 999;
  gSpriteX[0] = 0;
  gSpriteX[1] = 0;
  gSpriteX[2] = 0;
  gSpriteX[3] = 0;
  gSpriteY[0] = 0;
  gSpriteY[1] = 0;
  gSpriteY[2] = 0;
  gSpriteY[3] = 0;
  return;
}


// ===== MapEngineNearestTown @ 0002bb20

/* bsr helper of MapVoyageEngine: block in A3 (not on the stack).
   Named: NearestTown of the current fine position, stores the city pointer in +0x2e
   ---- C version (mapeng.c, C_CODE):
   cityOfs = the offset of the town nearest to the map point (NearestTown
   over townCount towns) from the engine base. */

void MapEngineNearestTown(VoyageState *block)

{
  short sVar1;
  
  sVar1 = NearestTown(block->mapX,block->mapY,block->townCount);
  block->cityOfs = block->citiesOfs + sVar1 * 0x1c;
  return;
}


// ===== MapToScreenCoords @ 0002bb42

/* bsr helper of MapVoyageEngine: block in A3, soft stack in A4 (exprSp); neither on the stack.
   Named: converts map fine coordinates into screen coordinates relative to the view, clamped
   ---- C version (mapeng.c, C_CODE):
   The block's map view origin applied to a fine position (x = map x * 256,
   y = map y * 128): the sprite position on the screen, each axis clamped to
   0 (off the range 0..360 / 0..255). */

void MapToScreenCoords(VoyageState *block,ushort *exprSp)

{
  uint uVar1;
  uint uVar2;
  ushort uVar3;
  
  *exprSp = *exprSp >> 3;
  *exprSp = *exprSp - block->viewY;
  *exprSp = *exprSp + 0x2c;
  uVar2 = *exprSp;
  if (0xff < (int)uVar2) {
    uVar2 = 0;
  }
  if ((int)uVar2 < 0) {
    uVar2 = 0;
  }
  uVar1 = exprSp[1];
  exprSp[1] = uVar2;
  *exprSp = uVar1 >> 3;
  *exprSp = *exprSp - block->viewX;
  *exprSp = *exprSp + 0x10;
  uVar3 = *exprSp;
  if (0x168 < (int)uVar3) {
    uVar3 = 0;
  }
  if ((int)uVar3 < 0) {
    uVar3 = 0;
  }
  *exprSp = uVar3;
  return;
}


// ===== MapFindPartyAtPosition @ 0002bb8a

/* bsr helper of MapVoyageEngine: block in A3, engine base in A5 (a5Base); neither on the stack.
   Named: index (1..3) of another party standing on the current map point, else 0
   ---- C version (mapeng.c, C_CODE):
   encounterParty = the number (1..3) of the first other party standing on
   the map point, 0 if none. */

void MapFindPartyAtPosition(VoyageState *block,byte *a5Base)

{
  int iVar1;
  int iVar2;
  int iVar3;
  
  block->encounterParty = 0;
  iVar1 = block->partyOfs;
  iVar3 = 1;
  while( true ) {
    if (3 < iVar3) {
      return;
    }
    iVar2 = iVar3 * 0x1c;
    if (((a5Base[(long)iVar2 + (long)iVar1 + 0xf] != 0) &&
        ((uint)a5Base[(long)iVar2 + (long)iVar1 + 1] == block->mapX)) &&
       ((uint)a5Base[(long)iVar2 + (long)iVar1 + 2] == block->mapY)) break;
    iVar3 = iVar3 + 1;
  }
  block->encounterParty = iVar3;
  return;
}


// ===== MapPlaceOtherParties @ 0002bbd0

/* bsr helper of MapVoyageEngine: block in A3, soft stack in A4 (exprSp), engine base in A5
   (a5Base); none on the stack.
   Named: places sprites for the other land parties (gOtherParties) on the screen
   The base A5 + engine[+0x94] is &gParty - 1, so base + 28*i + 1 / + 2 / + 0xF are
   gOtherParties[i-1].x / .y / .shipCount for i = 1..3.
   ---- C version (mapeng.c, C_CODE):
   Puts the other parties (gOtherParties[0..2]) into sprite slots 7, 5 and
   3, frame 43, at their map points. */

void MapPlaceOtherParties(VoyageState *block,ushort *exprSp,byte *a5Base)

{
  int iVar1;
  int iVar2;
  int iVar3;
  ushort *coordSp;
  
  for (iVar3 = 1; iVar3 < 4; iVar3 = iVar3 + 1) {
    iVar1 = block->partyOfs;
    iVar2 = iVar3 * 0x1c;
    if (a5Base[(long)iVar2 + (long)iVar1 + 0xf] != 0) {
      exprSp[-1] = (uint)a5Base[(long)iVar2 + (long)iVar1 + 1] << 8;
      coordSp = exprSp + -2;
      *coordSp = (uint)a5Base[(long)iVar2 + (long)iVar1 + 2] << 7;
      MapToScreenCoords(block,coordSp);
      iVar1 = iVar3 * -2 + 9;
      a5Base[iVar1 + block->spriteFrameOfs] = 0x2b;
      iVar1 = iVar1 * 2;
      *(ushort *)((long)gSpriteX + (long)iVar1) = *coordSp;
      *(ushort *)((long)gSpriteY + (long)iVar1) = exprSp[-1];
    }
  }
  return;
}


// ===== MapVoyageEngineExit @ 0002bc38

/* Shared exit of MapVoyageEngine: SP = fp - 4 frame, pops d6-d7/a3-a5, returns
   from the engine (never to the caller). */

void MapVoyageEngineExit(void)

{
  return;
}


// ===== SetCursorFromHeading @ 0002bc44

/* gMouseHeading = heading; puts the mouse at (160 + SinMul, 100 + CosMul), a circle of radius 100.
   ---- C version (mapeng.c, C_CODE):
   gMouseHeading = heading; puts the mouse on the circle of radius 100
   around the screen centre (160, 100) in that direction. */

void SetCursorFromHeading(short heading)

{
  short offset;
  Point pos;
  
  gMouseHeading = (uchar)heading;
  offset = CosMulReg(heading,-100);
  pos.v = offset + 100;
  offset = SinMul(heading,100);
  pos.h = offset + 160;
  GlobalToLocal(&pos);
  SetMousePosition(&pos);
  return;
}


// ===== MeleeStep @ 0002bc96

/* One step of the sword fight on block (kept in A3; A5 = 0x37D1C engine base).
   Game rules, see analysis/game_rules.md
   A5 offset fields (A5 = gEngineA5Base 0x37D1C; ofs = &global - A5):
     moveTableOfs +0x9C (0x235C, MeleeSetup) -> gFencingMoves; stateBaseOfs = +0x10 -> .states, -
   0x10 -> .joyToCommand
     playerStateOfs / oppStateOfs / playerPoseOfs / oppPoseOfs = stateBaseOfs + id * 0x18 ->
   gFencingMoves.states[id]:
       +0 partFrame[3], +3 partDx[3], +6 partDy[3], +9 pose, +0xA next[9], +0x13 altNext, +0x14
   step, +0x15 attack, +0x16 guard, +0x17 code
     spriteFrameOfs +0x84 (0x6772) -> gSpriteFrame[8]: 0..2 opponent parts, 3..5 player parts
     moveHistoryOfs +0x86 (0x680E) -> gMoveHistory_gLandUnits as byte[16] move history (the AI
   replays it with aiDelay)
     resultOfs +0x8A (0x6CA0) -> gEngineResult (event)
   ---- C version (meleeeng.c, C_CODE):
   runs frames of the sword fight on block until one of them sets an event, then writes
   the event to gEngineResult (through resultOfs) and returns.  The first call (frameCounter 0)
   only places the fencers and draws the men counts (event 4).  Each later frame (A.3):
   the player's input -> command -> state, his attack against the opponent's guard, the player's
   sprites (slots 3-5) and step, the move code into the history; the opponent replays that
   history with a random lag, attacks, is drawn (slots 0-2) and steps; AnimateSprites, the delayed
   sounds; every 16th frame the crew roll (crew melee) and the men counts; every 32nd the test
   for a fighter down; then the wait of 3 * (6 - skill - (mode != 0)) VBLs, skipped while a
   digitised sample plays.  Events: 1 won, 2 the player left the field, 3 lost, 4 the balance
   changed by 8 points (MeleeSetup redraws the morale labels and calls again). */

void MeleeStep(MeleeBlock *block)

{
  long lVar1;
  ulong uVar2;
  Point PVar3;
  int iVar4;
  int iVar5;
  short sVar6;
  short sVar7;
  byte bVar8;
  uint uVar9;
  undefined4 unaff_D6;
  int iVar10;
  char cVar11;
  bool bVar12;
  char cVar13;
  byte abStackY_e8 [128];
  ushort expr4;
  ushort aiDelay;
  ushort exprNext;
  ushort exprTop;
  byte *savedSp;
  
  savedSp = abStackY_e8 + 0x84;
  do {
    block->event = 0;
    block->queuedSound = SND_NONE;
    if (block->frameCounter == 0) {
      MeleeInitPositions(block,(ushort *)&savedSp);
      block->delayedSound1 = SND_CANNON_ENEMY;
      block->delayedSound2 = SND_CANNON_ENEMY;
      block->frameCounter = 1;
LAB_0002c5ec:
                    /* [C_CODE meleeeng.c] the men counts, 3 digits (not in the intro fight) */
      if (-1 < block->mode) {
        MoveTo(block->textXPlayer,block->textY);
        DrawNumberPaddedReg(block->menP,3);
        MoveTo(block->textXEnemy,block->textY);
        DrawNumberPaddedReg(block->menE,3);
      }
    }
    else {
      block->frameCounter = block->frameCounter + 1;
      block->distance = block->playerFrontX - (block->oppFrontX + 0x18);
      PVar3 = GetSteeringInput(STEER_MODE_ZONE_KEYS,(short)((ulong)unaff_D6 >> 0x10));
      block->joyX = PVar3.h;
      block->joyY = PVar3.v;
      exprTop = 0;
      if (0 < block->joyX) {
        exprTop = 8;
      }
      if (block->joyX < 0) {
        exprTop = exprTop + 4;
      }
      if (0 < block->joyY) {
        exprTop = exprTop + 2;
      }
      if (block->joyY < 0) {
        exprTop = exprTop + 1;
      }
      cVar11 = '\0';
      bVar12 = true;
      cVar13 = '\0';
      IsFireButton();
      if (!bVar12 && cVar13 == cVar11) {
        exprTop = exprTop + 0x10;
      }
      uVar9 = (exprTop ^ 0x1f) + 0x60;
      block->inputBits = uVar9;
                    /* A5[stateBaseOfs - 0x10 + bits] = gFencingMoves.joyToCommand[bits & 0xF]
                       (stateBaseOfs = moveTableOfs + 0x10 = gFencingMoves.states - A5) */
      block->command = (uint)gEngineA5Base[(int)((uVar9 & 0xf) + block->stateBaseOfs + -0x10)];
      exprTop = 0;
      if ((0x30 < block->distance) && ((block->inputBits & 4U) == 0)) {
        exprTop = 1;
        block->command = block->command + -2;
      }
      block->farFlag = exprTop;
                    /* A5[playerStateOfs + command + 9] =
                       gFencingMoves.states[playerState].next[command - 1] */
      bVar8 = gEngineA5Base[(long)(block->playerStateOfs + block->command) + 9];
      block->playerState = bVar8 & FS_INDEX_MASK;
      if (((bVar8 & 0x80) != 0) && ((block->inputBits & 0x10U) == 0)) {
                    /* A5[playerStateOfs + 0x13] = gFencingMoves.states[playerState].altNext */
        block->playerState = (uint)gEngineA5Base[(long)block->playerStateOfs + 0x13];
      }
      block->playerStateOfs = block->playerState * 0x18 + block->stateBaseOfs;
                    /* A5[playerStateOfs + 0x16] = gFencingMoves.states[playerState].guard */
      block->guardP = (uint)gEngineA5Base[(long)block->playerStateOfs + 0x16];
                    /* A5[playerStateOfs + 0x15] = gFencingMoves.states[playerState].attack */
      bVar8 = gEngineA5Base[(long)block->playerStateOfs + 0x15];
      block->attack = (uint)bVar8;
      if (bVar8 != 0) {
        block->guardP = FL_NONE;
        block->scratch = 4;
        block->queuedSound = SND_SWING;
        if ((block->guardE & block->attack) == FL_NONE) {
          if (block->distance < (int)((block->playerWeapon * -4 + 0x24) - (block->attack & 7U))) {
            block->hitFlash = block->hitFlash | 2;
            block->scratch = 5;
            block->queuedSound = SND_BLOW_PLAYER;
            block->guardP = FL_LOW|FL_MIDDLE|FL_HIGH;
            block->oppX = block->oppX + -4;
            iVar5 = block->playerWeapon + WEAPON_LONGSWORD;
            for (iVar10 = 0; iVar10 <= iVar5; iVar10 = iVar10 + 1) {
              MaybeMeleeShiftToPlayer(block,(ushort *)&savedSp);
              if ((block->attack & 8U) != 0) {
                MaybeMeleeShiftToPlayer(block,(ushort *)&savedSp);
              }
            }
            if (block->exhaustedSide == 1) {
              block->oppStateOfs = block->stateBaseOfs + 0x390;
            }
          }
        }
        else {
                    /* [C_CODE meleeeng.c] parried */
          if (block->distance < 0x24) {
            block->scratch = 7;
            block->queuedSound = SND_PARRY;
            block->playerState = ((int)(block->attack & 0xcU) >> 2) + FS_PARRIED_THRUST;
            block->playerStateOfs = block->stateBaseOfs + block->playerState * 0x18;
            block->attack = 0;
          }
        }
        MeleePlayPendingSound(block);
      }
                    /* [C_CODE meleeeng.c] the player's three parts, sprite slots 3-5 */
                    /* A5[playerStateOfs + 9] = gFencingMoves.states[playerState].pose */
      block->playerPose = (uint)gEngineA5Base[(long)block->playerStateOfs + 9];
      block->playerPoseOfs = block->playerPose * 0x18 + block->stateBaseOfs;
      uVar9 = block->playerPose << 2;
      lVar1 = (long)(int)uVar9;
      gSpriteAttr[5] = 0x20;
      for (iVar10 = 3; iVar10 < 6; iVar10 = iVar10 + 1) {
        block->scratch = block->playerPoseOfs + iVar10 + -3;
                    /* A5[scratch] = gFencingMoves.states[playerPose].partFrame[i - 3] (scratch =
                       playerPoseOfs + i - 3, i 3..5) */
        bVar8 = gEngineA5Base[block->scratch];
                    /* A5[scratch + 3] = gFencingMoves.states[playerPose].partDx[i - 3] */
        iVar5 = block->playerX - (int)(char)gEngineA5Base[(long)block->scratch + 3];
        if ((iVar10 != 4) && (block->playerFrontX = iVar5, (block->hitFlash & 1U) != 0)) {
          gSpriteAttr[5] = 0x60;
          gSpriteAttr[3] = ATTR_TINT1;
        }
                    /* A5[scratch + 6] = gFencingMoves.states[playerPose].partDy[i - 3] */
        iVar4 = (int)(char)gEngineA5Base[(long)block->scratch + 6] + block->playerY;
        if (iVar10 != 4) {
          uVar9 = (uint)(iVar10 != 3);
          iVar4 = *(char *)(lVar1 + 0x3201a + (long)(int)uVar9) + iVar4;
        }
        *(int *)((long)gSpriteY + (long)(iVar10 * 2)) = iVar4;
        if (iVar10 != 4) {
          iVar5 = gMeleePlayerSpriteOfs[0][(int)uVar9 + lVar1] + iVar5;
        }
        *(int *)((long)gSpriteX + (long)(iVar10 * 2)) = iVar5;
        bVar8 = bVar8 + 0x80;
                    /* A5[spriteFrameOfs + i] = gSpriteFrame[i] = partFrame + 0x80 (player bank,
                       slots 3..5) */
        gEngineA5Base[block->spriteFrameOfs + iVar10] = bVar8;
        if ((-0x6e < (char)bVar8) && ((char)bVar8 < -0x68)) {
          *(undefined2 *)((long)gSpriteX + (long)(iVar10 * 2)) = 0;
        }
      }
      block->hitFlash = block->hitFlash & 0xfe;
                    /* A5[playerStateOfs + 0x14] = gFencingMoves.states[playerState].step */
      bVar8 = gEngineA5Base[(long)block->playerStateOfs + 0x14];
      if ((bVar8 & 0x80) == 0) {
        exprTop = -(uint)bVar8;
      }
      else {
        exprTop = bVar8 & 0x7f;
      }
      if (0 < block->farFlag) {
        exprTop = exprTop - 8;
      }
      if ((block->distance < 0x11) && ((int)exprTop < 0)) {
        exprTop = 0;
      }
      block->playerX = exprTop + block->playerX;
      if (296 < block->playerX) {
        block->event = 2;
      }
                    /* [C_CODE meleeeng.c] the move code into the history slot of this frame pair */
                    /* A5[playerStateOfs + 0x17] = gFencingMoves.states[playerState].code */
                    /* A5[moveHistoryOfs + ((frameCounter >> 1) & 0xF)] = gMoveHistory_gLandUnits
                       byte n (16-byte move history) = code */
      gEngineA5Base[(int)(block->moveHistoryOfs + ((uint)block->frameCounter >> 1 & 0xf))] =
           gEngineA5Base[(long)block->playerStateOfs + 0x17];
      block->distance = block->playerFrontX - (block->oppFrontX + 0x18);
      iVar10 = block->moveHistoryOfs;
      uVar9 = block->frameCounter;
      aiDelay = RandomMod(block->skill * -3 + 0xf);
      if (block->exhaustedSide == 3) {
        aiDelay = aiDelay & 1;
      }
                    /* A5[moveHistoryOfs + (((frameCounter >> 1) - aiDelay) & 0xF)] =
                       gMoveHistory_gLandUnits byte n (AI replays the player's move) */
      exprTop = (ushort)gEngineA5Base[(int)(iVar10 + ((uVar9 >> 1) - aiDelay & 0xf))];
      if (block->aiButtonMode == 0) {
        exprTop = exprTop & 0x7f;
      }
      if (0 < block->aiButtonMode) {
        exprTop = exprTop | 0x80;
      }
      block->command = exprTop;
      bVar12 = 0x30 < block->distance;
      if (bVar12) {
        block->command = 4;
      }
      exprTop = (ushort)bVar12;
      block->farFlag = exprTop;
                    /* A5[oppStateOfs + (command & 0xF) + 9] =
                       gFencingMoves.states[oppState].next[command - 1] */
      bVar8 = gEngineA5Base[(long)(int)(block->oppStateOfs + (block->command & 0xfU)) + 9];
      block->oppState = bVar8 & FS_INDEX_MASK;
      if (((bVar8 & 0x80) != 0) && ((block->command & 0x80U) != 0)) {
                    /* A5[oppStateOfs + 0x13] = gFencingMoves.states[oppState].altNext */
        block->oppState = (uint)gEngineA5Base[(long)block->oppStateOfs + 0x13];
      }
      block->oppStateOfs = block->oppState * 0x18 + block->stateBaseOfs;
                    /* A5[oppStateOfs + 0x16] = gFencingMoves.states[oppState].guard */
      block->guardE = (uint)gEngineA5Base[(long)block->oppStateOfs + 0x16];
                    /* A5[oppStateOfs + 0x15] = gFencingMoves.states[oppState].attack */
      bVar8 = gEngineA5Base[(long)block->oppStateOfs + 0x15];
      block->attack = (uint)bVar8;
      if (bVar8 != 0) {
        block->guardE = FL_NONE;
        block->scratch = 4;
        block->queuedSound = SND_SWING;
        if ((block->guardP & block->attack) == FL_NONE) {
          iVar10 = block->skill;
          cVar11 = -(iVar10 != 0);
          if (0 < iVar10) {
            cVar11 = iVar10 != 0;
          }
          if (block->distance <
              (int)((cVar11 * 8 + 0x1c + block->enemyWeapon * -4) - (block->attack & 7U))) {
            block->hitFlash = block->hitFlash | 1;
            block->guardE = FL_LOW|FL_MIDDLE|FL_HIGH;
            block->scratch = 6;
            block->queuedSound = SND_BLOW_OPPONENT;
            block->playerX = block->playerX + 4;
            iVar5 = block->enemyWeapon + WEAPON_LONGSWORD;
            for (iVar10 = 0; iVar10 <= iVar5; iVar10 = iVar10 + 1) {
              MaybeMeleeShiftToEnemy(block,(ushort *)&savedSp);
              if ((block->attack & 8U) != 0) {
                MaybeMeleeShiftToEnemy(block,(ushort *)&savedSp);
              }
            }
            if (block->exhaustedSide == 3) {
              block->playerStateOfs = block->stateBaseOfs + 0x390;
            }
          }
        }
        else {
                    /* [C_CODE meleeeng.c] parried */
          if (block->distance < 0x24) {
            block->scratch = 7;
            block->queuedSound = SND_PARRY;
            block->oppState = ((int)(block->attack & 0xcU) >> 2) + FS_PARRIED_THRUST;
            block->oppStateOfs = block->stateBaseOfs + block->oppState * 0x18;
            block->attack = 0;
          }
        }
        MeleePlayPendingSound(block);
      }
                    /* [C_CODE meleeeng.c] the opponent's three parts, sprite slots 0-2 */
                    /* A5[oppStateOfs + 9] = gFencingMoves.states[oppState].pose */
      block->oppPose = (uint)gEngineA5Base[(long)block->oppStateOfs + 9];
      block->oppPoseOfs = block->oppPose * 0x18 + block->stateBaseOfs;
      uVar9 = block->oppPose << 2;
      lVar1 = (long)(int)uVar9;
      for (iVar10 = 0; iVar10 < 3; iVar10 = iVar10 + 1) {
        block->scratch = block->oppPoseOfs + iVar10;
                    /* A5[scratch] = gFencingMoves.states[oppPose].partFrame[i] (scratch =
                       oppPoseOfs + i, i 0..2) */
        bVar8 = gEngineA5Base[block->scratch];
                    /* A5[scratch + 3] = gFencingMoves.states[oppPose].partDx[i] */
        iVar5 = (int)(char)gEngineA5Base[(long)block->scratch + 3] + block->oppX;
        if ((iVar10 != 1) && (block->oppFrontX = iVar5, (block->hitFlash & 2U) != 0)) {
          gSpriteAttr[2] = ATTR_TINT2;
          gSpriteAttr[0] = ATTR_TINT2;
        }
                    /* A5[scratch + 6] = gFencingMoves.states[oppPose].partDy[i] */
        iVar4 = (int)(char)gEngineA5Base[(long)block->scratch + 6] + block->oppY;
        if (iVar10 != 1) {
          uVar9 = (uint)(iVar10 != 0);
          iVar4 = *(char *)(lVar1 + 0x320a6 + (long)(int)uVar9) + iVar4;
        }
        *(int *)((long)gSpriteY + (long)(iVar10 * 2)) = iVar4;
        if (iVar10 != 1) {
          iVar5 = gMeleeOpponentSpriteOfs[0][(int)uVar9 + lVar1] + iVar5;
        }
        *(int *)((long)gSpriteX + (long)(iVar10 * 2)) = iVar5;
        bVar8 = bVar8 + 0xa0;
                    /* A5[spriteFrameOfs + i] = gSpriteFrame[i] = partFrame + 0x20 + 0x80 (opponent
                       bank, slots 0..2) */
        gEngineA5Base[block->spriteFrameOfs + iVar10] = bVar8;
        if ((0xb2 < bVar8) && (bVar8 < 0xb8)) {
          *(undefined2 *)((long)gSpriteX + (long)(iVar10 * 2)) = 0;
        }
      }
      block->hitFlash = block->hitFlash & 0xfd;
      if ((int)block->oppPose < 0x20) {
                    /* A5[oppStateOfs + 0x14] = gFencingMoves.states[oppState].step */
        exprTop = (ushort)gEngineA5Base[(long)block->oppStateOfs + 0x14];
        if ((gEngineA5Base[(long)block->oppStateOfs + 0x14] & 0x80) != 0) {
          exprTop = -(exprTop & 0x7f);
        }
        if (block->oppX < 80) {
          if (99 < (int)exprTop) {
            exprTop = 99;
          }
          if ((int)exprTop < 0) {
            exprTop = 0;
          }
        }
        if (0 < block->farFlag) {
          exprTop = exprTop + 8;
        }
        block->oppX = exprTop + block->oppX;
      }
      if (block->oppX < 50) {
        block->event = 1;
      }
      AnimateSprites();
      if (block->delayedSound2 != SND_CANNON_ENEMY) {
        PlaySound(block->delayedSound2);
      }
      block->delayedSound2 = block->delayedSound1;
      block->delayedSound1 = SND_CANNON_ENEMY;
      if ((block->frameCounter & 0xfU) == 0) {
        if (block->mode == 0) {
          sVar6 = RandomMod((block->menP + 8U >> 2) * block->playerPoints);
          sVar7 = RandomMod((block->menE + 8U >> 2) * block->enemyPoints);
          block->queuedSound = SND_NONE;
          if (sVar7 < sVar6) {
            block->queuedSound = SND_VOLLEY_PIRATES;
            iVar10 = (block->menE - ((uint)(block->menE + block->menP) >> 6)) + -1;
            if (9999 < iVar10) {
              iVar10 = 9999;
            }
            if (iVar10 < 1) {
              iVar10 = 1;
            }
            block->menE = iVar10;
            if (iVar10 == 1) {
              block->exhaustedSide = 1;
            }
            MaybeMeleeShiftToPlayer(block,(ushort *)&savedSp);
          }
          else {
            block->queuedSound = SND_VOLLEY_DEFENDERS;
            iVar10 = (block->menP - ((uint)(block->menP + block->menE) >> 6)) + -1;
            if (9999 < iVar10) {
              iVar10 = 9999;
            }
            if (iVar10 < 1) {
              iVar10 = 1;
            }
            block->menP = iVar10;
            if (iVar10 == 1) {
              block->exhaustedSide = 3;
            }
            MaybeMeleeShiftToEnemy(block,(ushort *)&savedSp);
          }
          MeleePlayPendingSound(block);
        }
        goto LAB_0002c5ec;
      }
    }
    if ((block->frameCounter & 0x1fU) == 0) {
      if (block->playerState == FS_DOWN) {
        block->event = 3;
      }
      if (block->oppState == FS_DOWN) {
        block->event = 1;
      }
    }
    bVar12 = gSamplePlaying;
    bVar12 = gSamplePlaying;
                    /* [C_CODE meleeeng.c] the frame delay, from now (A.6) */
    if (bVar12 == false) {
      uVar9 = -block->skill + 6;
      if (block->mode != 0) {
        uVar9 = -block->skill + 5;
      }
      lVar1 = gVblCount;
      do {
        uVar2 = gVblCount;
      } while (uVar2 < lVar1 + (ulong)uVar9 * 3);
    }
    if (block->event != 0) {
                    /* [C_CODE meleeeng.c] StoreResult, then MeleeStepExit */
                    /* A5[resultOfs] = gEngineResult = event */
      gEngineA5Base[block->resultOfs] = (byte)block->event;
                    /* WARNING: Subroutine does not return */
      MeleeStepExit();
    }
  } while( true );
}


// ===== MaybeMeleeShiftToPlayer @ 0002c69e

/* bsr helper of MeleeStep: block in A3, soft stack in A4 (exprSp); neither on the stack.
   Named: fencing/melee: moves one point from the enemy (+0x72) to the player (+0xa); enemy at 0 ->
   result 1
   ---- C version (meleeeng.c, C_CODE):
   moves one balance point from the enemy to the player, if the
   enemy has one.  Every 8th point of the player sets event 4 (redraw the morale labels); the
   enemy left with less than 1 is exhausted (exhaustedSide 1). */

void MaybeMeleeShiftToPlayer(MeleeBlock *block,ushort *exprSp)

{
  ushort uVar1;
  
  if (0 < block->enemyPoints) {
    block->playerPoints = block->playerPoints + 1;
    if ((block->playerPoints & 7U) == 0) {
      block->event = 4;
    }
    uVar1 = block->enemyPoints - 1;
    exprSp[-1] = uVar1;
    block->enemyPoints = uVar1;
    if ((int)exprSp[-1] < 1) {
      block->exhaustedSide = 1;
    }
  }
  return;
}


// ===== MaybeMeleeShiftToEnemy @ 0002c6dc

/* bsr helper of MeleeStep: block in A3, soft stack in A4 (exprSp); neither on the stack.
   Named: inverse: moves one point from the player (+0xa) to the enemy (+0x72); player at 0 ->
   result 3
   ---- C version (meleeeng.c, C_CODE):
   the mirror image; the player left with less than 1 point is
   exhausted (exhaustedSide 3). */

void MaybeMeleeShiftToEnemy(MeleeBlock *block,ushort *exprSp)

{
  ushort uVar1;
  
  if (0 < block->playerPoints) {
    block->enemyPoints = block->enemyPoints + 1;
    if ((block->enemyPoints & 7U) == 0) {
      block->event = 4;
    }
    uVar1 = block->playerPoints - 1;
    exprSp[-1] = uVar1;
    block->playerPoints = uVar1;
    if ((int)exprSp[-1] < 1) {
      block->exhaustedSide = 3;
    }
  }
  return;
}


// ===== MeleeInitPositions @ 0002c71a

/* bsr helper of MeleeStep: block in A3, soft stack in A4 (exprSp); neither on the stack.
   Named: sets the start positions of both fencers and a random first move
   ---- C version (meleeeng.c, C_CODE):
   the start positions of both fencers (player 200, opponent 141, both at y 182), state
   0 for both, the opponent's button mode 1 - rnd(4), and event 4 (the first step returns at
   once). */

void MeleeInitPositions(MeleeBlock *block,ushort *exprSp)

{
  short sVar1;
  ushort *puVar2;
  
  block->playerX = 200;
  block->oppX = 141;
  exprSp[-1] = 0xb6;
  block->playerY = 182;
  block->oppY = exprSp[-1];
  block->stateBaseOfs = block->moveTableOfs + 0x10;
  block->playerStateOfs = block->stateBaseOfs;
  puVar2 = exprSp + -1;
  *puVar2 = 1;
  sVar1 = RandomMod(4);
  *puVar2 = *puVar2 - sVar1;
  block->aiButtonMode = *puVar2;
  block->oppStateOfs = block->stateBaseOfs;
  block->event = 4;
  return;
}


// ===== MeleePlayPendingSound @ 0002c76e

/* bsr helper of MeleeStep: block in A3 (not on the stack).
   Named: plays the queued sound (+0x3e) or flags the special clash sounds 5/6
   ---- C version (meleeeng.c, C_CODE):
   plays the queued sound, if any, and clears the queue.  The two blows go into the
   delay line instead: SND_BLOW_OPPONENT into slot 1 (plays a frame later), SND_BLOW_PLAYER into
   slot 2 (plays at the end of this frame, after the hit is drawn). */

void MeleePlayPendingSound(MeleeBlock *block)

{
  SoundId id;
  
  id = block->queuedSound;
  if (id != SND_NONE) {
    if (id == SND_BLOW_OPPONENT) {
      block->delayedSound1 = SND_BLOW_OPPONENT;
    }
    else if (id == SND_BLOW_PLAYER) {
      block->delayedSound2 = SND_BLOW_PLAYER;
    }
    else {
      PlaySound(id);
    }
    block->queuedSound = SND_NONE;
  }
  return;
}


// ===== MeleeStepExit @ 0002c7a2

/* Shared exit of MeleeStep: SP from the engine frame, pops d6-d7/a3-a5, returns from
   the engine (never to the caller). */

void MeleeStepExit(void)

{
  return;
}


// ===== SinMulThunk @ 0002c7ae

/* SinMul(angle, r) with stack arguments.
   ---- C version (asmutil.c, C_CODE):
   r * sin(angle) / 256 (SinMul with stack arguments, 0x2C7AE); angle 0..255
   is a full turn. */

short SinMulThunk(short angle,short r)

{
  short sVar1;
  
  sVar1 = SinMul(angle,r);
  return sVar1;
}


// ===== CosMul @ 0002c7b8

/* CosMulReg(angle, r) with stack arguments (falls into it).
   ---- C version (asmutil.c, C_CODE):
   r * cos(angle) / 256 (0x2C7B8): SinMul of angle + 64. */

short CosMul(short angle,short r)

{
  uint uVar1;
  uint uVar2;
  
  uVar1 = angle + 0x40;
  uVar2 = uVar1 & 0xff;
  if ((char)uVar1 < '\0') {
    r = -r;
    uVar2 = uVar1 & 0x7f;
  }
  return (short)((ulong)((long)(int)(uint)gSineTable[(int)uVar2] * (long)r) >> 8);
}


// ===== CosMulReg @ 0002c7c0

/* r * cos(angle) / 256: angle + 0x40, falls into SinMul. */

short CosMulReg(short angle,short r)

{
  uint uVar1;
  uint uVar2;
  
  uVar1 = angle + 0x40;
  uVar2 = uVar1 & 0xff;
  if ((char)uVar1 < '\0') {
    r = -r;
    uVar2 = uVar1 & 0x7f;
  }
  return (short)((ulong)((long)(int)(uint)gSineTable[(int)uVar2] * (long)r) >> 8);
}


// ===== SinMul @ 0002c7c4

/* r * sin(angle) / 256, angle 0..255 a full turn (gSineTable, second half negates r). */

short SinMul(short angle,short r)

{
  uint uVar1;
  
  uVar1 = angle & 0xff;
  if ((char)angle < '\0') {
    r = -r;
    uVar1 = angle & 0x7f;
  }
  return (short)((ulong)((long)(int)(uint)gSineTable[(int)uVar1] * (long)r) >> 8);
}


// ===== IntToPString @ 0002c7e2

/* Pascal string of value (length byte, '-', digits) via gPowersOf10W.
   ---- C version (asmutil.c, C_CODE):
   Writes value as a Pascal string to buf (0x2C7E2): the length byte, a '-'
   for a negative value, then the digits without leading zeros. -32768 comes
   out as "-32768" (neg.w leaves 0x8000, which then counts as 32768). No NUL. */

void IntToPString(short value,char *buf)

{
  uint uVar1;
  ulong uVar2;
  int iVar3;
  char *pcVar4;
  char *pcVar5;
  char *pcVar6;
  
  pcVar4 = buf + 1;
  if (value == 0) {
    pcVar6 = buf + 2;
    *pcVar4 = '0';
  }
  else {
    pcVar5 = pcVar4;
    if (value < 0) {
      pcVar5 = buf + 2;
      *pcVar4 = '-';
      value = -value;
    }
    uVar2 = (ulong)(uint)value;
    iVar3 = 0xc;
    do {
      iVar3 = iVar3 + -2;
    } while (value - *(int *)((long)gPowersOf10W + (long)iVar3) < 0);
    do {
      uVar1 = *(uint *)((long)gPowersOf10W + (long)iVar3);
      pcVar6 = pcVar5 + 1;
      *pcVar5 = (char)(uVar2 / uVar1) + '0';
      uVar2 = (ulong)(int)(uVar2 % (ulong)uVar1);
      iVar3 = iVar3 + -2;
      pcVar5 = pcVar6;
    } while (iVar3 != 0);
  }
  *buf = ((char)pcVar6 - (char)buf) + -1;
  return;
}


// ===== BlockMoveBackward @ 0002c82e

/* Copies count bytes from src to dst starting at the end (overlap-safe).
   ---- C version (asmutil.c, C_CODE):
   Copies count bytes from src to dst, starting at the end (0x2C82E), so that
   an overlapping move to a higher address is safe. Like the assembly's dbf
   loop, count is an unsigned word (-1 copies 65,535 bytes) while the start
   offset src + count is signed. */

void BlockMoveBackward(void *src,void *dst,short count)

{
  undefined1 *puVar1;
  undefined1 *puVar2;
  
  puVar1 = (undefined1 *)((long)count + (long)src);
  puVar2 = (undefined1 *)((long)count + (long)dst);
  while (count = count + -1, count != -1) {
    puVar1 = puVar1 + -1;
    puVar2 = puVar2 + -1;
    *puVar2 = *puVar1;
  }
  return;
}


// ===== DrawNumberPadded @ 0002c83c

/* DrawNumberPaddedReg(value, width) with stack arguments (falls into it).
   ---- C version (asmutil.c, C_CODE):
   Draws value right-aligned to |width| characters at the pen of gThePort
   (DrawNumberPadded 0x2C83C, DrawNumberPaddedReg 0x2C844), padded in front
   with the blank glyph 0xCA (width > 0) or '0' (width < 0). As in the
   assembly, the field width is the low byte of width (signed, |-128| stays
   -128 and gives no padding) while the pad character goes by the sign of
   the whole word. */

void DrawNumberPadded(short value,short width)

{
  int padCount;
  char cVar1;
  char *extraout_A0;
  char *p;
  char widthHi;
  char absWidth;
  char digits [256];
  
  IntToPString(value,digits);
  absWidth = (char)width;
  if (absWidth < '\0') {
    absWidth = -absWidth;
  }
  cVar1 = absWidth - *extraout_A0;
  if (cVar1 != '\0' && *extraout_A0 <= absWidth) {
    padCount = (int)cVar1;
    BlockMoveBackward(extraout_A0 + 1,extraout_A0 + 1 + padCount,CONCAT11(cVar1 >> 7,*extraout_A0));
    digits[0] = (char)padCount + digits[0];
    cVar1 = -0x36;
    p = digits + 1;
    if (width < 0) {
      cVar1 = '0';
    }
    while (padCount = padCount + -1, padCount != -1) {
      *p = cVar1;
      p = p + 1;
    }
  }
  DrawText(gThePort,digits + 1,(int)digits[0]);
  return;
}


// ===== DrawNumberPaddedReg @ 0002c844

/* Draws value right-aligned to |width| characters, padded with the blank glyph 0xCA
   (width > 0) or '0' (width < 0), through gTextPort. */

void DrawNumberPaddedReg(short value,short width)

{
  int padCount;
  char cVar1;
  char *extraout_A0;
  char *p;
  char widthHi;
  char absWidth;
  char digits [256];
  
  IntToPString(value,digits);
  absWidth = (char)width;
  if (absWidth < '\0') {
    absWidth = -absWidth;
  }
  cVar1 = absWidth - *extraout_A0;
  if (cVar1 != '\0' && *extraout_A0 <= absWidth) {
    padCount = (int)cVar1;
    BlockMoveBackward(extraout_A0 + 1,extraout_A0 + 1 + padCount,CONCAT11(cVar1 >> 7,*extraout_A0));
    digits[0] = (char)padCount + digits[0];
    cVar1 = -0x36;
    p = digits + 1;
    if (width < 0) {
      cVar1 = '0';
    }
    while (padCount = padCount + -1, padCount != -1) {
      *p = cVar1;
      p = p + 1;
    }
  }
  DrawText(gThePort,digits + 1,(int)digits[0]);
  return;
}


// ===== RandomMod @ 0002c8b2

/* XbiosRandom() % |n|; 0 for n == 0.
   Game rules, see analysis/game_rules.md
   ---- C version (asmutil.c, C_CODE):
   RandomMod (0x2C8B2) with a stack argument (the assembly takes n in D0):
   XbiosRandom() % |n|, 0 for n == 0. |-32768| is 32768 (divu by 0x8000).
   Game rules, see analysis/game_rules.md. */

short RandomMod(short n)

{
  ulong uVar1;
  short sVar2;
  
  sVar2 = 0;
  if (n != 0) {
    if (n < 0) {
      n = -n;
    }
    uVar1 = XbiosRandom();
    sVar2 = (short)(uVar1 % (ulong)(uint)n);
  }
  return sVar2;
}


// ===== SDiv @ 0002c8c8

/* dividend / divisor (signed words); 0 for divisor 0.
   Game rules, see analysis/game_rules.md
   ---- C version (asmutil.c, C_CODE):
   SDiv (0x2C8C8) with stack arguments (the assembly takes D0 = divisor,
   D1 = dividend): dividend / divisor, signed words, rounded towards zero;
   0 for divisor 0. -32768 / -1 overflows divs, which leaves the dividend.
   Game rules, see analysis/game_rules.md. */

short SDiv(short divisor,short dividend)

{
  int iVar1;
  
  iVar1 = 0;
  if (divisor != 0) {
    iVar1 = dividend / divisor;
  }
  return iVar1;
}


// ===== WaitTicks @ 0002c8d4

/* Busy-waits ticks VBLs (gVblCount).
   Named: busy-waits n VBL ticks (0x3820c)
   ---- C version (asmutil.c, C_CODE):
   Busy-waits ticks vertical blanks (0x2C8D4): until gVblCount reaches its
   value at the start + ticks (an unsigned compare, as the assembly's bcs). */

void WaitTicks(long ticks)

{
  long lVar1;
  ulong uVar2;
  
  lVar1 = gVblCount;
  do {
    uVar2 = gVblCount;
  } while (uVar2 < (ulong)(lVar1 + ticks));
  return;
}


// ===== WaitTicksReg @ 0002c8d8

/* WaitTicks with the tick count in D0: busy-waits until gVblCount reaches start + ticks. */

void WaitTicksReg(long ticks)

{
  long lVar1;
  ulong uVar2;
  
  lVar1 = gVblCount;
  do {
    uVar2 = gVblCount;
  } while (uVar2 < (ulong)(lVar1 + ticks));
  return;
}


// ===== XbiosRandom @ 0002c8f0

/* XBIOS Random() >> 8: 16 random bits.
   ---- C version (asmutil.c, C_CODE):
   XBIOS Random() >> 8 (0x2C8F0): 16 random bits. */

ulong XbiosRandom(void)

{
  ulong uVar1;
  
  uVar1 = Random();
  return uVar1 >> 8;
}


// ===== DrawTileString @ 0002c8fc

/* Draws count 8x8 tiles (char 'P' = tile 0 of gMapTiles, 32 bytes, 4 planes) at pixel x, line y of
   screen
   with MOVEP; transparent: tile pixels of colour 15 leave the screen as it is.
   ---- C version (asmutil.c, C_CODE):
   Draws count 8x8 map tiles (0x2C8FC) at pixel x, line y of screen: tiles
   holds one character per tile, 'P' (80) being tile 0 of gMapTiles (32
   bytes: 8 rows of the 4 plane bytes). x is taken down to a multiple of 8;
   the tiles go to the plane bytes at even / odd offsets of each 16-pixel
   group. With transparent, the tile's colour-15 pixels leave the screen as
   it is.
   Like the assembly, the screen offset and the tile offset are unsigned
   words (zero-extended): a character below 'P' reads 64 KB minus its
   distance past gMapTiles. The assembly also adds the upper words of the
   caller's D0 and D6, which are 0 at every call site (moveq / word moves). */

void DrawTileString(char *tiles,void *screen,short x,short y,short count,short transparent)

{
  undefined4 uVar1;
  byte bVar2;
  undefined2 uVar3;
  undefined4 in_D0;
  uint uVar5;
  ulong uVar4;
  ulong uVar6;
  int iVar7;
  undefined4 unaff_D6;
  byte *pbVar8;
  byte *pbVar9;
  ulong *puVar10;
  byte *pbVar11;
  
  uVar4 = CONCAT22((int)((ulong)in_D0 >> 0x10),x) & 0xfffffff8;
  uVar5 = (uint)uVar4 >> 1;
  uVar4 = CONCAT22((int)(uVar4 >> 0x10),uVar5) & 0xfffffffb;
  if ((uVar5 & 4) != 0) {
    uVar4 = CONCAT22((int)(uVar4 >> 0x10),(int)uVar4 + 1);
  }
  pbVar8 = (byte *)((long)screen +
                   uVar4 + CONCAT22((int)((ulong)unaff_D6 >> 0x10),
                                    *(undefined2 *)((long)gScreenRowOffset + (long)(y * 2))));
  while (count = count + -1, count != -1) {
    pbVar11 = (byte *)(tiles + 1);
    if (transparent == 0) {
      uVar4 = (ulong)(((byte)*tiles - 0x50) * 0x20);
      uVar1 = *(undefined4 *)((long)gMapTiles[0].rows + uVar4);
      *pbVar8 = (byte)((ulong)uVar1 >> 0x18);
      pbVar8[2] = (byte)((ulong)uVar1 >> 0x10);
      pbVar8[4] = (byte)((ulong)uVar1 >> 8);
      pbVar8[6] = (byte)uVar1;
      uVar1 = *(undefined4 *)((long)gMapTiles[0].rows + uVar4 + 4);
      pbVar8[0xa0] = (byte)((ulong)uVar1 >> 0x18);
      pbVar8[0xa2] = (byte)((ulong)uVar1 >> 0x10);
      pbVar8[0xa4] = (byte)((ulong)uVar1 >> 8);
      pbVar8[0xa6] = (byte)uVar1;
      uVar1 = *(undefined4 *)((long)gMapTiles[0].rows + uVar4 + 8);
      pbVar8[0x140] = (byte)((ulong)uVar1 >> 0x18);
      pbVar8[0x142] = (byte)((ulong)uVar1 >> 0x10);
      pbVar8[0x144] = (byte)((ulong)uVar1 >> 8);
      pbVar8[0x146] = (byte)uVar1;
      uVar1 = *(undefined4 *)((long)gMapTiles[0].rows + uVar4 + 0xc);
      pbVar8[0x1e0] = (byte)((ulong)uVar1 >> 0x18);
      pbVar8[0x1e2] = (byte)((ulong)uVar1 >> 0x10);
      pbVar8[0x1e4] = (byte)((ulong)uVar1 >> 8);
      pbVar8[0x1e6] = (byte)uVar1;
      uVar1 = *(undefined4 *)((long)gMapTiles[0].rows + uVar4 + 0x10);
      pbVar8[0x280] = (byte)((ulong)uVar1 >> 0x18);
      pbVar8[0x282] = (byte)((ulong)uVar1 >> 0x10);
      pbVar8[0x284] = (byte)((ulong)uVar1 >> 8);
      pbVar8[0x286] = (byte)uVar1;
      uVar1 = *(undefined4 *)((long)gMapTiles[0].rows + uVar4 + 0x14);
      pbVar8[800] = (byte)((ulong)uVar1 >> 0x18);
      pbVar8[0x322] = (byte)((ulong)uVar1 >> 0x10);
      pbVar8[0x324] = (byte)((ulong)uVar1 >> 8);
      pbVar8[0x326] = (byte)uVar1;
      uVar1 = *(undefined4 *)((long)gMapTiles[0].rows + uVar4 + 0x18);
      pbVar8[0x3c0] = (byte)((ulong)uVar1 >> 0x18);
      pbVar8[0x3c2] = (byte)((ulong)uVar1 >> 0x10);
      pbVar8[0x3c4] = (byte)((ulong)uVar1 >> 8);
      pbVar8[0x3c6] = (byte)uVar1;
      uVar1 = *(undefined4 *)((long)gMapTiles[0].rows + uVar4 + 0x1c);
      pbVar8[0x460] = (byte)((ulong)uVar1 >> 0x18);
      pbVar8[0x462] = (byte)((ulong)uVar1 >> 0x10);
      pbVar8[0x464] = (byte)((ulong)uVar1 >> 8);
      pbVar8[0x466] = (byte)uVar1;
    }
    else {
      iVar7 = 7;
      pbVar9 = pbVar8;
      puVar10 = (ulong *)((long)gMapTiles[0].rows + (ulong)(((byte)*tiles - 0x50) * 0x20));
      do {
        uVar4 = *puVar10;
        uVar5 = (uint)uVar4 & (uint)(uVar4 >> 0x10);
        bVar2 = ~((byte)(uVar5 >> 8) & (byte)uVar5);
        uVar3 = CONCAT11(bVar2,bVar2);
        uVar6 = (ulong)*pbVar9 << 0x18 | (ulong)pbVar9[2] << 0x10 | (ulong)pbVar9[4] << 8 |
                (ulong)pbVar9[6];
        uVar6 = uVar6 ^ CONCAT22(uVar3,uVar3) & (uVar6 ^ uVar4);
        *pbVar9 = (byte)(uVar6 >> 0x18);
        pbVar9[2] = (byte)(uVar6 >> 0x10);
        pbVar9[4] = (byte)(uVar6 >> 8);
        pbVar9[6] = (byte)uVar6;
        pbVar9 = pbVar9 + 0xa0;
        iVar7 = iVar7 + -1;
        puVar10 = puVar10 + 1;
      } while (iVar7 != -1);
    }
    uVar4 = (ulong)pbVar8 & 1;
    pbVar8 = (byte *)((ulong)pbVar8 | 1);
    tiles = (char *)pbVar11;
    if (uVar4 != 0) {
      pbVar8 = pbVar8 + 7;
    }
  }
  return;
}


// ===== StopCurrentSound @ 0002c9d8

/* If a tune was ever selected (gSelectedSound != 0; it is never cleared) sends PlaySound(9),
   which stops all sounds, samples included. */

void StopCurrentSound(void)

{
  if (gSelectedSound != SND_CANNON_ENEMY) {
    PlaySound(SND_STOP_ALL);
  }
  return;
}


// ===== SelectSound @ 0002c9f4

/* StopCurrentSound if gSelectedSound != 0, then gSelectedSound = gTuneSelectTable[(group - 1) * 4 +
   index]
   (no range check). Groups: 1 title / pirate points, 2 random good news (index 0..7, reaching into
   group 3),
   3 lost-relative news (index gLostRelative), 4 promotion, wedding, loading. Does not play: see
   PlaySelectedSound. */

void SelectSound(TuneGroup group,short index)

{
  if (gSelectedSound != SND_CANNON_ENEMY) {
    StopCurrentSound();
  }
  gSelectedSound = (uint)gTuneSelectTable[(long)index + (long)(int)(group - TUNE_GROUP_TITLE) * 4];
  return;
}


// ===== PlaySelectedSound @ 0002ca32

/* If group != -1: SelectSound(group, index). Then PlaySound(gSelectedSound).
   PlaySelectedSound(-1, -1) plays the tune chosen earlier by SelectSound. */

void PlaySelectedSound(TuneGroup group,short index)

{
  if (group != TUNE_GROUP_KEEP) {
    SelectSound(group,index);
  }
  PlaySound(gSelectedSound);
  return;
}


// ===== IsSoundPlaying @ 0002ca60

/* ORs the ticksLeft of the 3 channels: non-zero while any channel plays.
   ---- C version (sound.c, C_CODE):
   non-zero while any channel plays (the three ticksLeft ORed). */

short IsSoundPlaying(void)

{
  return gSoundChannels[2].ticksLeft | gSoundChannels[1].ticksLeft | gSoundChannels[0].ticksLeft;
}


// ===== StopAllSounds @ 0002ca80

/* Patches the sound interrupt switch at 0x2CD80 to rts (off), stops all three sound channels
   (0x2CB70) and
   zeroes the PSG registers except the mixer (0x2CA9E), then patches it back to nop (on).
   ---- C version (sound.c, C_CODE):
   sound 9: with the tick off, MIDI notes off and the PSG reset; the tick is then on
   again, even if SoundOff had turned it off. */

void StopAllSounds(void)

{
  SoundUpdateChannels = 0x4e75;
  AllChannelsMidiNoteOff();
  ResetSoundChip();
  SoundUpdateChannels = 0x4e71;
  return;
}


// ===== ResetSoundChip @ 0002ca9e

/* ClearSoundChannels, zeroes YM registers 13..0 except the mixer, then falls into
   YMMixerSetBits(0x3F): all tone and noise off.
   ---- C version (sound.c, C_CODE):
   clears the channels, zeroes PSG registers 13..0 except the mixer, then mixer |= 0x3F
   (all tone and noise off). */

void ResetSoundChip(void)

{
  int iVar1;
  byte bVar2;
  
  ClearSoundChannels();
  iVar1 = 0xd;
  do {
    if (iVar1 != 7) {
      YMWriteReg((byte)iVar1,0);
    }
    iVar1 = iVar1 + -1;
  } while (iVar1 != -1);
  bVar2 = YMReadReg(7);
  YMWriteReg(7,bVar2 | 0x3f);
  return;
}


// ===== YMMixerSetBits @ 0002cab8

/* Mixer (reg 7) |= bits: turns tone/noise off.
   ---- C version (sound.c, C_CODE):
   (YMMixerSetBits): mixer (reg 7) |= bits, turning tone / noise off. */

void __killD012A3 YMMixerSetBits(short bits)

{
  byte bVar1;
  
  bVar1 = YMReadReg(7);
  YMWriteReg(7,(byte)bits | bVar1);
  return;
}


// ===== YMMixerClearBits @ 0002cac6

/* Mixer (reg 7) &= mask: turns tone/noise on. */

void __killD012A3 YMMixerClearBits(short mask)

{
  byte bVar1;
  
  bVar1 = YMReadReg(7);
  PSG_RegSelect = 7;
  PSG_RegWrite = (byte)mask & bVar1;
  return;
}


// ===== YMWriteReg @ 0002cad0

/* Writes D1 to YM2149 register D0 (IPL 7 around it). Clobbers A3.
   ---- C version (sound.c, C_CODE):
   (register entry YMWriteReg): PSG register reg = value, with the IPL at 7. */

void __killA3 YMWriteReg(byte reg,byte value)

{
  PSG_RegSelect = reg;
  PSG_RegWrite = value;
  return;
}


// ===== YMReadReg @ 0002cae4

/* Returns YM2149 register D0 in D1.b (upper D1 unchanged). Clobbers A3.
   ---- C version (sound.c, C_CODE):
   (YMReadReg): PSG register reg (0..255), with the IPL at 7. */

byte __killD1A3 YMReadReg(byte reg)

{
  byte bVar1;
  
  PSG_RegSelect = reg;
  bVar1 = PSG_RegSelect;
  return bVar1;
}


// ===== ClearSoundChannels @ 0002caf6

/* Zeroes 0x38082..0x38175: gSavedVolumes and the 3 gSoundChannels.
   ---- C version (sound.c, C_CODE):
   zeroes gSoundStateStart, gSavedVolumes and the three channels (0x38082..0x38175). */

void ClearSoundChannels(void)

{
  int iVar1;
  byte *pbVar2;
  
  pbVar2 = &gSavedConterm;
  iVar1 = 0x79;
  do {
    pbVar2 = pbVar2 + -2;
    pbVar2[0] = 0;
    pbVar2[1] = 0;
    iVar1 = iVar1 + -1;
  } while (-1 < iVar1);
  return;
}


// ===== YMReadReg16 @ 0002cb10

/* Reads registers reg (low) and reg+1 (high) as one word; D0 ends as reg+1. */

ushort __killD012A3 YMReadReg16(short reg)

{
  byte bVar1;
  byte bVar2;
  
  bVar1 = YMReadReg((byte)reg);
  bVar2 = YMReadReg((byte)reg + 1);
  return CONCAT11(bVar2,bVar1);
}


// ===== YMWriteReg16 @ 0002cb26

/* Writes value to registers reg (low byte) and reg+1 (high byte); D0 ends as reg+1. */

void __killD012A3 YMWriteReg16(short reg,ushort value)

{
  YMWriteReg((byte)reg,(byte)value);
  YMWriteReg((byte)reg + 1,(byte)(value >> 8));
  return;
}


// ===== SoundOff @ 0002cb32

/* Sound command 10. Unless already off: patches 0x2CD80 to rts (the channel update stops),
   saves PSG volumes 8..10 in gSavedVolumes and zeroes them, then falls into AllChannelsMidiNoteOff.
   ---- C version (sound.c, C_CODE):
   sound 10: unless already off, stops the tick, saves PSG volumes 8..10 and zeroes
   them, and sends the MIDI note-offs. */

void SoundOff(void)

{
  int iVar1;
  int iVar2;
  SoundChannel *pSVar3;
  
  if (SoundUpdateChannels != 0x4e75) {
    SoundUpdateChannels = 0x4e75;
    gSavedVolumes[0] = YMReadReg(8);
    YMWriteReg(8,0);
    gSavedVolumes[1] = YMReadReg(9);
    YMWriteReg(9,0);
    gSavedVolumes[2] = YMReadReg(10);
    YMWriteReg(10,0);
    ChannelMidiNoteOff(gSoundChannels);
    ChannelMidiNoteOff(gSoundChannels + 1);
    if ((int)gSoundChannels[2].midiNote < 0) {
      gSoundChannels[2].midiVelocity = 0;
      iVar1 = 2;
      iVar2 = gMidiQueueTail;
      pSVar3 = gSoundChannels + 2;
      do {
        gMidiQueue[iVar2] = *(byte *)&pSVar3->midiNote;
        iVar2 = iVar2 + 1;
        if (0x1d < iVar2) {
          iVar2 = 0;
        }
        iVar1 = iVar1 + -1;
        pSVar3 = (SoundChannel *)((long)&pSVar3->midiNote + 1);
      } while (iVar1 != -1);
      gMidiQueueTail = iVar2;
      MIDI_AciaCtrl = 0xb5;
      return;
    }
  }
  return;
}


// ===== AllChannelsMidiNoteOff @ 0002cb70

/* ChannelMidiNoteOff for channels 0, 1, 2 (the last one by falling through).
   ---- C version (sound.c, C_CODE):
   ChannelMidiNoteOff for channels 0, 1, 2. */

void AllChannelsMidiNoteOff(void)

{
  int iVar1;
  int iVar2;
  SoundChannel *pSVar3;
  
  ChannelMidiNoteOff(gSoundChannels);
  ChannelMidiNoteOff(gSoundChannels + 1);
  if (-1 < (int)gSoundChannels[2].midiNote) {
    return;
  }
  gSoundChannels[2].midiVelocity = 0;
  iVar1 = 2;
  iVar2 = gMidiQueueTail;
  pSVar3 = gSoundChannels + 2;
  do {
    gMidiQueue[iVar2] = *(byte *)&pSVar3->midiNote;
    iVar2 = iVar2 + 1;
    if (0x1d < iVar2) {
      iVar2 = 0;
    }
    iVar1 = iVar1 + -1;
    pSVar3 = (SoundChannel *)((long)&pSVar3->midiNote + 1);
  } while (iVar1 != -1);
  gMidiQueueTail = iVar2;
  MIDI_AciaCtrl = 0xb5;
  return;
}


// ===== ChannelMidiNoteOff @ 0002cb8a

/* If ch->midiNote has bit 15 set: velocity 0 and MidiSend3(ch) (falls into the thunk).
   ---- C version (sound.c, C_CODE):
   (ChannelMidiNoteOff): if a MIDI note is on in ch, sends its note-off (velocity 0). */

void __saveall ChannelMidiNoteOff(SoundChannel *ch)

{
  int iVar1;
  int iVar2;
  
  if (-1 < (int)ch->midiNote) {
    return;
  }
  ch->midiVelocity = 0;
  iVar1 = 2;
  iVar2 = gMidiQueueTail;
  do {
    gMidiQueue[iVar2] = *(byte *)&ch->midiNote;
    iVar2 = iVar2 + 1;
    if (0x1d < iVar2) {
      iVar2 = 0;
    }
    iVar1 = iVar1 + -1;
    ch = (SoundChannel *)((long)&ch->midiNote + 1);
  } while (iVar1 != -1);
  gMidiQueueTail = iVar2;
  MIDI_AciaCtrl = 0xb5;
  return;
}


// ===== MidiSend3 @ 0002cb94

/* Thunk: JMP 0x2E47A MidiSend3 (msg in A0). Called (JSR) by SoundUpdateChannel;
   the RTS after it at 0x2CB9A is never reached. */

void __saveall MidiSend3(byte *msg)

{
  int iVar1;
  int iVar2;
  
  iVar1 = 2;
  iVar2 = gMidiQueueTail;
  do {
    gMidiQueue[iVar2] = *msg;
    iVar2 = iVar2 + 1;
    if (0x1d < iVar2) {
      iVar2 = 0;
    }
    iVar1 = iVar1 + -1;
    msg = msg + 1;
  } while (iVar1 != -1);
  gMidiQueueTail = iVar2;
  MIDI_AciaCtrl = 0xb5;
  return;
}


// ===== SoundOn @ 0002cb9c

/* Sound command 11. Unless already on: patches 0x2CD80 back to nop and restores the volumes.
   ---- C version (sound.c, C_CODE):
   sound 11: unless already on, starts the tick again and restores the volumes. */

void SoundOn(void)

{
  if (SoundUpdateChannels == 0x4e71) {
    return;
  }
  SoundUpdateChannels = 0x4e71;
  YMWriteReg(8,gSavedVolumes[0]);
  YMWriteReg(9,gSavedVolumes[1]);
  YMWriteReg(10,gSavedVolumes[2]);
  return;
}


// ===== PlaySound @ 0002cbd2

/* Sound driver entry: ids above 0x17 are ignored; otherwise Supexec(gSoundStartTable[id])
   with D1-D3/A0-A3 saved. See ApplySoundDriver.java for the id list.
   ---- C version (sound.c, C_CODE):
   sound driver entry. Ids above 0x17 are ignored; otherwise gSoundStartTable[id]
   runs in supervisor mode. */

void PlaySound(SoundId id)

{
  if ((int)id < 0x18) {
    Supexec(*(void **)((long)gSoundStartTable + (long)(int)(id * 4)));
    return;
  }
  return;
}


// ===== SoundInit @ 0002cc5a

/* Once (gSoundInstalled): Supexec(SoundSaveConterm), ClearSoundChannels, MidiInstall,
   PlaySound(9), Supexec(SoundInstallTimerA).
   ---- C version (sound.c, C_CODE):
   once: conterm, the channels cleared, MIDI installed, StopAllSounds, the tick on. */

void SoundInit(void)

{
  if (gSoundInstalled == -1) {
    return;
  }
  gSoundInstalled = -1;
  Supexec(SoundSaveConterm);
  ClearSoundChannels();
  MidiInstall();
  PlaySound(SND_STOP_ALL);
  Supexec(SoundInstallTimerA);
  return;
}


// ===== SoundInstallTimerA @ 0002cca2

/* Supexec callback: IPL 7; saves vector 0x134 in gSoundOldTimerA, installs
   SoundTimerAInterrupt, enables and unmasks Timer A, TADR 0xCC, TACR 7 (/200: 2457600/200/204 =
   60.2 Hz); IPL 3.
   ---- C version (sound.c, C_CODE):
   (Supexec): IPL 7, Timer A vector -> SndTimerAIntr (the old one saved),
   Timer A enabled and unmasked, TADR 0xCC, TACR 7 (2457600 / 200 / 204 = 60.2 Hz), IPL 3. */

void SoundInstallTimerA(void)

{
  byte bVar1;
  
  gSoundOldTimerA = gVectors.mfp_timerA;
  gVectors.mfp_timerA = SoundTimerAInterrupt;
  bVar1 = MFP_IMRA;
  MFP_IMRA = bVar1 | 0x20;
  bVar1 = MFP_IERA;
  MFP_IERA = bVar1 | 0x20;
  bVar1 = MFP_ISRA;
  MFP_ISRA = bVar1 & 0xdf;
  MFP_TADR = 0xcc;
  MFP_TACR = 7;
  return;
}


// ===== SoundShutdown @ 0002ccde

/* If installed: PlaySound(9), Supexec(SoundRemoveTimerA), Supexec(SoundRestoreConterm),
   then jumps to MidiRemove.
   ---- C version (sound.c, C_CODE):
   if installed, undoes SoundInit: StopAllSounds, Timer A, conterm, MIDI. */

void SoundShutdown(void)

{
  if (gSoundInstalled == 0) {
    return;
  }
  gSoundInstalled = 0;
  PlaySound(SND_STOP_ALL);
  Supexec(SoundRemoveTimerA);
  Supexec(SoundRestoreConterm);
  MidiRemove();
  return;
}


// ===== SoundRemoveTimerA @ 0002cd20

/* Supexec callback: restores vector 0x134, disables and masks Timer A.
   ---- C version (sound.c, C_CODE):
   (Supexec): IPL 7, the Timer A vector restored, Timer A disabled and masked, IPL 3. */

void SoundRemoveTimerA(void)

{
  byte bVar1;
  
  gVectors.mfp_timerA = gSoundOldTimerA;
  bVar1 = MFP_IMRA;
  MFP_IMRA = bVar1 & 0xdf;
  bVar1 = MFP_IERA;
  MFP_IERA = bVar1 & 0xdf;
  return;
}


// ===== SoundTimerAInterrupt @ 0002cd42

/* Timer A interrupt: saves all registers, SoundUpdateChannels, clears the in-service bit, rte. */

void SoundTimerAInterrupt(void)

{
  byte bVar1;
  
  SoundUpdateChannels();
  bVar1 = MFP_ISRA;
  MFP_ISRA = bVar1 & 0xdf;
  return;
}


// ===== SoundSaveConterm @ 0002cd58

/* Supexec callback: saves conterm in gSavedConterm, then key click off, key repeat off,
   bell on.
   ---- C version (sound.c, C_CODE):
   (Supexec): saves conterm, then key click off, bell on, key repeat off. */

void SoundSaveConterm(void)

{
  gSavedConterm = conterm;
  conterm = gSavedConterm & 0xfc | 4;
  return;
}


// ===== SoundRestoreConterm @ 0002cd74

/* Supexec callback: conterm = gSavedConterm.
   ---- C version (sound.c, C_CODE):
   (Supexec): conterm = gSavedConterm. */

void SoundRestoreConterm(void)

{
  conterm = gSavedConterm;
  return;
}


// ===== SoundUpdateChannels @ 0002cd7e

/* Two patchable words: 0x2CD7E (rts while a sound is being started) and 0x2CD80
   (rts while the sound is off). Then SoundUpdateChannel for channels 0, 1 and 2 (falls through for
   2).
   ---- C version (sound.c, C_CODE):
   (SoundUpdateChannels): the tick, called by SndTimerAIntr (sndvec.s): nothing
   while a sound is being started or the sound is off; else channels 0, 1, 2. */

void SoundUpdateChannels(void)

{
  int iVar1;
  ushort uVar2;
  byte bVar3;
  byte *pbVar4;
  ushort *puVar5;
  
  SoundUpdateChannel(gSoundChannels,0);
  SoundUpdateChannel(gSoundChannels + 1,1);
  if (gSoundChannels[2].ticksLeft == 0) {
    return;
  }
  gSoundChannels[2].ticksLeft = gSoundChannels[2].ticksLeft + -1;
  if (gSoundChannels[2].ticksLeft != 0) {
    if (gSoundChannels[2].midiOffTime == gSoundChannels[2].ticksLeft) {
      gSoundChannels[2].midiVelocity = 0;
      MidiSend3((byte *)(gSoundChannels + 2));
    }
    if (gSoundChannels[2].pitchSlide != 0) {
      uVar2 = YMReadReg16(4);
      YMWriteReg16(4,gSoundChannels[2].pitchSlide + uVar2);
    }
    if (gSoundChannels[2]._16_4_ != 0) {
      iVar1 = gSoundChannels[2].noiseStepCount + -1;
      gSoundChannels[2].noiseStepCount = iVar1;
      if (iVar1 == 0) {
        gSoundChannels[2].noiseStepCount = gSoundChannels[2].noiseStepPeriod;
        bVar3 = YMReadReg(6);
        YMWriteReg(6,(char)gSoundChannels[2].noiseStep + bVar3 & 0x1f);
      }
    }
    if (gSoundChannels[2]._10_4_ == 0) {
      return;
    }
    iVar1 = gSoundChannels[2].volStepCount + -1;
    gSoundChannels[2].volStepCount = iVar1;
    if (iVar1 == 0) {
      gSoundChannels[2].volStepCount = gSoundChannels[2].volStepPeriod;
      bVar3 = YMReadReg(10);
      YMWriteReg(10,(char)gSoundChannels[2].volStep + bVar3 & 0xf);
      return;
    }
    return;
  }
  if ((*gSoundChannels[2].dataPtr == 0) ||
     (puVar5 = ParseSoundCommands(gSoundChannels + 2,gSoundChannels[2].dataPtr,2), 0xf000 < *puVar5)
     ) {
    SoundChannelMixerOff(2);
    YMWriteReg(10,0);
    pbVar4 = &gSavedConterm;
    iVar1 = 0x27;
    do {
      pbVar4 = pbVar4 + -2;
      pbVar4[0] = 0;
      pbVar4[1] = 0;
      iVar1 = iVar1 + -1;
    } while (-1 < iVar1);
    return;
  }
  gSoundChannels[2].ticksLeft = *puVar5;
  uVar2 = puVar5[1];
  if (uVar2 == 0xffff) {
LAB_0002cf6a:
    gSoundChannels[2].volStep = 0;
    YMWriteReg(10,0);
  }
  else {
    if ((int)uVar2 < 0) {
      gSoundChannels[2].midiVelocity = 0x4000;
      gSoundChannels[2].midiNote = uVar2;
      MidiSend3((byte *)(gSoundChannels + 2));
      if (gMusicOn == MUSIC_OFF) goto LAB_0002cf6a;
      uVar2 = gNotePeriods[(uVar2 & 0xff) - 0x18];
    }
    YMWriteReg16(4,uVar2 & 0xfff);
    gSoundChannels[2].volStep = gSoundChannels[2].volStepPerNote;
    YMWriteReg(10,(byte)gSoundChannels[2].volume);
  }
  gSoundChannels[2].dataPtr = puVar5 + 2;
  return;
}


// ===== SoundUpdateChannel @ 0002cda2

/* One tick of a channel: if ticksLeft: --ticksLeft. At 0 the next note is read (ParseSoundCommands
   first; a 0 or
   an unknown opcode mutes the channel, volume 0 and clears the record). ticksLeft == midiOffTime:
   MIDI note off.
   Then pitch slide, noise step and volume step.
   ---- C version (sound.c, C_CODE):
   (SoundUpdateChannel; ch in A0, chan in D3): one tick of a channel. If it plays,
   ticksLeft counts down; at 0 the next note is read. Otherwise the MIDI note-off at
   midiOffTime, then the pitch slide, the noise step and the volume step. */

void SoundUpdateChannel(SoundChannel *ch,short channel)

{
  long lVar1;
  long lVar2;
  char cVar3;
  int iVar4;
  ushort uVar5;
  byte bVar6;
  SoundChannel *pSVar7;
  ushort *puVar8;
  
  if (ch->ticksLeft == 0) {
    return;
  }
  ch->ticksLeft = ch->ticksLeft + -1;
  cVar3 = (char)channel;
  if (ch->ticksLeft != 0) {
    if (ch->midiOffTime == ch->ticksLeft) {
      ch->midiVelocity = 0;
      MidiSend3((byte *)ch);
    }
    if (ch->pitchSlide != 0) {
      uVar5 = YMReadReg16(channel * 2);
      YMWriteReg16(channel * 2,ch->pitchSlide + uVar5);
    }
    lVar1._0_2_ = ch->noiseStepCount;
    lVar1._2_2_ = ch->noiseStepPeriod;
    if ((lVar1 != 0) && (iVar4 = ch->noiseStepCount + -1, ch->noiseStepCount = iVar4, iVar4 == 0)) {
      ch->noiseStepCount = ch->noiseStepPeriod;
      bVar6 = YMReadReg(6);
      YMWriteReg(6,(char)ch->noiseStep + bVar6 & 0x1f);
    }
    lVar2._0_2_ = ch->volStepCount;
    lVar2._2_2_ = ch->volStepPeriod;
    if (lVar2 == 0) {
      return;
    }
    iVar4 = ch->volStepCount + -1;
    ch->volStepCount = iVar4;
    if (iVar4 == 0) {
      ch->volStepCount = ch->volStepPeriod;
      bVar6 = YMReadReg(cVar3 + 8U);
      YMWriteReg(cVar3 + 8U,(char)ch->volStep + bVar6 & 0xf);
      return;
    }
    return;
  }
                    /* [C_CODE sound.c] the next note */
  if ((*ch->dataPtr == 0) || (puVar8 = ParseSoundCommands(ch,ch->dataPtr,channel), 0xf000 < *puVar8)
     ) {
                    /* [C_CODE sound.c] ChanMute: (inside the tick): the channel ends: mixer off,
                       volume 0, the record cleared. */
    SoundChannelMixerOff(channel);
    YMWriteReg(cVar3 + 8,0);
    pSVar7 = ch + 1;
    iVar4 = 0x27;
    do {
      pSVar7 = (SoundChannel *)(pSVar7[-1].unused + 0x26);
      pSVar7->midiNote = 0;
      iVar4 = iVar4 + -1;
    } while (-1 < iVar4);
    return;
  }
  ch->ticksLeft = *puVar8;
  uVar5 = puVar8[1];
  if (uVar5 == 0xffff) {
LAB_0002cf6a:
                    /* [C_CODE sound.c] volume 0 */
    ch->volStep = 0;
    YMWriteReg(cVar3 + 8,0);
  }
  else {
    if ((int)uVar5 < 0) {
      ch->midiNote = uVar5;
      ch->midiVelocity = 0x4000;
      MidiSend3((byte *)ch);
                    /* MIDI note: sent above; if gMusicOn the PSG plays it too, period
                       gNotePeriods[key - 0x18]
                       (no range check), else the PSG channel rests (volume 0). */
      if (gMusicOn == MUSIC_OFF) goto LAB_0002cf6a;
      uVar5 = gNotePeriods[(uVar5 & 0xff) - 0x18];
    }
                    /* [C_CODE sound.c] the tone period */
    YMWriteReg16(channel * 2,uVar5 & 0xfff);
    ch->volStep = ch->volStepPerNote;
    YMWriteReg(cVar3 + 8,(byte)ch->volume);
  }
  ch->dataPtr = puVar8 + 2;
  return;
}


// ===== SoundChannelMixerOff @ 0002ce58

/* Mixer |= 9 rol channel: tone and noise of that channel off.
   ---- C version (sound.c, C_CODE):
   (SoundChannelMixerOff, inside the tick): tone and noise of channel chan off. */

void __killD012A3 SoundChannelMixerOff(short channel)

{
  YMMixerSetBits((uint)(byte)('\t' << ((ulong)(uint)channel & 0x3f) |
                             9U >> 8 - ((ulong)(uint)channel & 0x3f)));
  return;
}


// ===== StartSoundOnFreeChannel @ 0002ce62

/* Starts data on the first idle channel (0, 1, 2); does nothing if all play.
   ---- C version (sound.c, C_CODE):
   (data in A2): starts data on the first idle channel; nothing if all three play. */

void StartSoundOnFreeChannel(ushort *data)

{
  SoundChannel *ch;
  
  if (gSoundChannels[0].ticksLeft == 0) {
    ch = gSoundChannels;
  }
  else if (gSoundChannels[1].ticksLeft == 0) {
    ch = gSoundChannels + 1;
  }
  else {
    if (gSoundChannels[2].ticksLeft != 0) {
      return;
    }
    ch = gSoundChannels + 2;
  }
  _SoundUpdateChannels = 0x4e75;
  StartChannelSound(ch,data);
  _SoundUpdateChannels = 0x4e71;
  return;
}


// ===== PlayNoiseBurst @ 0002ce88

/* StartNoiseBurst(level) with D1-D3/A0-A3 saved (not via Supexec). MapVoyageEngine calls it every
   frame
   with VoyageState.noiseLevel: the sea noise while sailing (0 loud .. 0xFC silent).
   ---- C version (sound.c, C_CODE):
   StartNoiseBurst(level), not through Supexec: MapVoyageEngine calls it every frame
   with VoyageState.noiseLevel. */

void PlayNoiseBurst(ushort level)

{
  StartNoiseBurst((ulong)level);
  return;
}


// ===== StartNoiseBurst @ 0002ce9c

/* level 0 (loud) .. 255 (silent): the noise period of the three records = max(5, level >> 3) (their
   ticks stay 0x1E) and the three
   FFE0 volumes = gDigiVolumeTable[level], patched into gSndNoiseBurst; falls into ReplayNoiseBurst
   (noise period 0x1F on channels 2, 1, 0).
   ---- C version (sound.c, C_CODE):
   (level in D0): the sea noise. The noise period of the three records becomes
   max(5, level >> 3), their FFE0 volumes gDigiVolumeTable[level] (0 loud .. 255 silent);
   then ReplayNoiseBurst. */

void StartNoiseBurst(ulong level)

{
  gSndNoiseBurst[0][5] = (uint)(level >> 3) & 0x1fff;
  if (gSndNoiseBurst[0][5] < 6) {
    gSndNoiseBurst[0][5] = 5;
  }
                    /* D0 = level * 3: gDigiVolumeTable[level] -> FFE0 volumes of the 3
                       gSndNoiseBurst records */
  gSndNoiseBurst[0][1] = (ushort)gDigiVolumeTable[level][0];
  gSndNoiseBurst[1][1] = (ushort)gDigiVolumeTable[level][1];
  gSndNoiseBurst[2][1] = (ushort)gDigiVolumeTable[level][2];
  gSndNoiseBurst[1][5] = gSndNoiseBurst[0][5];
  gSndNoiseBurst[2][5] = gSndNoiseBurst[0][5];
  StartSoundOnChannel2(gSndNoiseBurst[2]);
  StartSoundOnChannel1(gSndNoiseBurst[1]);
  _SoundUpdateChannels = 0x4e75;
  StartChannelSound(gSoundChannels,gSndNoiseBurst[0]);
  _SoundUpdateChannels = 0x4e71;
  return;
}


// ===== ReplayNoiseBurst @ 0002cee6

/* Sound command 8: starts the three gSndNoiseBurst records on channels 2, 1, 0.
   ---- C version (sound.c, C_CODE):
   sound 8: the three noise records on channels 2, 1, 0. */

void ReplayNoiseBurst(void)

{
  StartSoundOnChannel2(gSndNoiseBurst[2]);
  StartSoundOnChannel1(gSndNoiseBurst[1]);
  _SoundUpdateChannels = 0x4e75;
  StartChannelSound(gSoundChannels,gSndNoiseBurst[0]);
  _SoundUpdateChannels = 0x4e71;
  return;
}


// ===== StartSoundOnChannel0 @ 0002cf00

/* StartChannelSound(&gSoundChannels[0], data) with 0x2CD7E patched to rts
   around it (shared tail at 0x2CF20).
   ---- C version (sound.c, C_CODE):
   / 0x2CF0C / 0x2CF18 (data in A2): StartChannelSound on channel 0 / 1 / 2, with the
   tick held off (0x2CD7E = rts) meanwhile. Callable from user mode (PlayNoiseBurst). */

void StartSoundOnChannel0(ushort *data)

{
  _SoundUpdateChannels = 0x4e75;
  StartChannelSound(gSoundChannels,data);
  _SoundUpdateChannels = 0x4e71;
  return;
}


// ===== StartSoundOnChannel1 @ 0002cf0c

/* As StartSoundOnChannel0 for channel 1. */

void StartSoundOnChannel1(ushort *data)

{
  _SoundUpdateChannels = 0x4e75;
  StartChannelSound(gSoundChannels + 1,data);
  _SoundUpdateChannels = 0x4e71;
  return;
}


// ===== StartSoundOnChannel2 @ 0002cf18

/* As StartSoundOnChannel0 for channel 2; holds the shared tail. */

void StartSoundOnChannel2(ushort *data)

{
  _SoundUpdateChannels = 0x4e75;
  StartChannelSound(gSoundChannels + 2,data);
  _SoundUpdateChannels = 0x4e71;
  return;
}


// ===== StartChannelSound @ 0002cf3a

/* dataStart = loopStart = dataPtr = data, ticksLeft = 1 (starts next tick).
   ---- C version (sound.c, C_CODE):
   (StartChannelSound): dataStart = loopStart = dataPtr = data; ticksLeft = 1 (the
   first note is read at the next tick). */

void __saveall StartChannelSound(SoundChannel *ch,ushort *data)

{
  ch->dataStart = data;
  ch->loopStart = data;
  ch->dataPtr = data;
  ch->ticksLeft = 1;
  return;
}


// ===== ParseSoundCommands @ 0002cfda

/* Executes the FFxx opcodes at data (list in ApplySoundDriver.java)
   and returns the position of the first non-opcode word (or of an unknown opcode).
   ---- C version (sound.c, C_CODE):
   (ch in A0, data in A2, chan in D3; inside the tick): runs the FFxx opcodes at data
   and returns the first word that is not one, or the word after an unknown opcode. */

ushort * __killD012A2A3 ParseSoundCommands(SoundChannel *ch,ushort *data,short channel)

{
  int iVar1;
  ushort uVar2;
  byte bVar3;
  ushort *puVar4;
  ushort *puVar5;
  
  do {
    while( true ) {
      while( true ) {
        while( true ) {
          while( true ) {
            while( true ) {
              while( true ) {
                while( true ) {
                  if (*data < 0xf001) {
                    return data;
                  }
                  puVar4 = data + 1;
                  uVar2 = *data;
                  if (uVar2 != 0xffff) break;
                  ch->pitchSlide = *puVar4;
                  data = data + 2;
                }
                if (uVar2 != 0xfffe) break;
                ch->pitchSlide = 0;
                data = puVar4;
              }
              if (uVar2 != 0xfffd) break;
              ch->volStepPeriod = *puVar4;
              ch->volStepCount = *puVar4;
              ch->volStepPerNote = data[2];
              ch->volStep = data[2];
              data = data + 3;
            }
            if (uVar2 != 0xfffc) break;
            ch->volStep = 0;
            data = puVar4;
          }
          if (uVar2 != 0xfffb) break;
          ch->noiseStepPeriod = *puVar4;
          ch->noiseStepCount = *puVar4;
          ch->noiseStep = data[2];
          data = data + 3;
        }
        if (uVar2 != 0xfffa) break;
        ch->noiseStep = 0;
        data = puVar4;
      }
      if (uVar2 != 0xffe0) break;
      data = data + 2;
      uVar2 = *puVar4;
LAB_0002d058:
      ch->volume = uVar2;
      YMWriteReg((char)channel + 8,(byte)uVar2);
    }
    if (uVar2 == 0xffde) {
      puVar5 = data + 2;
      YMWriteReg16(0xb,*puVar4);
      data = data + 3;
      YMWriteReg(0xd,(byte)*puVar5);
      uVar2 = 0x10;
      goto LAB_0002d058;
    }
    if (uVar2 == 0xfff9) {
      data = data + 2;
      if (*puVar4 == 0) {
LAB_0002d096:
        ch->loopStart = data;
      }
      else {
        if (ch->loopCount == 0) {
          ch->loopCount = *puVar4;
        }
        else {
          iVar1 = ch->loopCount + -1;
          ch->loopCount = iVar1;
          if (iVar1 == 0) goto LAB_0002d096;
        }
        data = ch->loopStart;
      }
    }
    else {
      if (uVar2 == 0xffc0) {
        ch->pitchSlide = 0;
        ch->volStep = 0;
        ch->noiseStep = 0;
        data = ch->dataStart;
        goto LAB_0002d096;
      }
      if (uVar2 == 0xffbf) {
        data = data + 2;
        YMWriteReg(6,(byte)*puVar4);
      }
      else if (uVar2 == 0xffdf) {
        SoundChannelMixerOff(channel);
        data = data + 2;
        bVar3 = (byte)*puVar4;
        YMMixerClearBits(CONCAT11((char)(*puVar4 >> 8),
                                  bVar3 << ((ulong)(uint)channel & 0x3f) |
                                  bVar3 >> 8 - ((ulong)(uint)channel & 0x3f)));
      }
      else {
        if (uVar2 != 0xfff8) {
          return puVar4;
        }
        data = data + 2;
        ch->midiOffTime = *puVar4;
      }
    }
  } while( true );
}


// ===== PlayTune12 @ 0002d110

/* Supexec'd by PlaySound: sound 12: tune on channels 0-2 (two channels for 14).
   ---- C version (sound.c, C_CODE):
   .. 0x2D214, sounds 12..21 (Supexec'd by PlaySound): a tune on channels 0, 1, 2
   (tune 14: 0 and 1), each channel started on its own. */

void PlayTune12(void)

{
  StartSoundOnChannel0((ushort *)gTune12_ch0);
  StartSoundOnChannel1((ushort *)gTune12_ch1);
  StartSoundOnChannel2((ushort *)gTune12_ch2);
  return;
}


// ===== PlayTune13 @ 0002d12e

/* Supexec'd by PlaySound: sound 13. */

void PlayTune13(void)

{
  StartSoundOnChannel0((ushort *)gTune13_ch0);
  StartSoundOnChannel1((ushort *)gTune13_ch1);
  StartSoundOnChannel2((ushort *)gTune13_ch2);
  return;
}


// ===== PlayTune14 @ 0002d14c

/* Supexec'd by PlaySound: sound 14 (channels 0 and 1). */

void PlayTune14(void)

{
  StartSoundOnChannel0((ushort *)gTune14_ch0);
  StartSoundOnChannel1((ushort *)gTune14_ch1);
  return;
}


// ===== PlayTune15 @ 0002d160

/* Supexec'd by PlaySound: sound 15. */

void PlayTune15(void)

{
  StartSoundOnChannel0((ushort *)gTune15_ch0);
  StartSoundOnChannel1((ushort *)gTune15_ch1);
  StartSoundOnChannel2((ushort *)gTune15_ch2);
  return;
}


// ===== PlayTune16 @ 0002d17e

/* Supexec'd by PlaySound: sound 16. */

void PlayTune16(void)

{
  StartSoundOnChannel0((ushort *)gTune16_ch0);
  StartSoundOnChannel1((ushort *)gTune16_ch1);
  StartSoundOnChannel2((ushort *)gTune16_ch2);
  return;
}


// ===== PlayTune17 @ 0002d19c

/* Supexec'd by PlaySound: sound 17. */

void PlayTune17(void)

{
  StartSoundOnChannel0((ushort *)gTune17_ch0);
  StartSoundOnChannel1((ushort *)gTune17_ch1);
  StartSoundOnChannel2((ushort *)gTune17_ch2);
  return;
}


// ===== PlayTune18 @ 0002d1ba

/* Supexec'd by PlaySound: sound 18. */

void PlayTune18(void)

{
  StartSoundOnChannel0((ushort *)gTune18_ch0);
  StartSoundOnChannel1((ushort *)gTune18_ch1);
  StartSoundOnChannel2((ushort *)gTune18_ch2);
  return;
}


// ===== PlayTune19 @ 0002d1d8

/* Supexec'd by PlaySound: sound 19. */

void PlayTune19(void)

{
  StartSoundOnChannel0((ushort *)gTune19_ch0);
  StartSoundOnChannel1((ushort *)gTune19_ch1);
  StartSoundOnChannel2((ushort *)gTune19_ch2);
  return;
}


// ===== PlayTune20 @ 0002d1f6

/* Supexec'd by PlaySound: sound 20. */

void PlayTune20(void)

{
  StartSoundOnChannel0((ushort *)gTune20_ch0);
  StartSoundOnChannel1((ushort *)gTune20_ch1);
  StartSoundOnChannel2((ushort *)gTune20_ch2);
  return;
}


// ===== PlayTune21 @ 0002d214

/* Supexec'd by PlaySound: sound 21. */

void PlayTune21(void)

{
  StartSoundOnChannel0((ushort *)gTune21_ch0);
  StartSoundOnChannel1((ushort *)gTune21_ch1);
  StartSoundOnChannel2((ushort *)gTune21_ch2);
  return;
}


// ===== PlayShotMissSound @ 0002d232

/* Supexec'd by PlaySound: sound 3: gSndShotMiss on a free channel.
   ---- C version (sound.c, C_CODE):
   sound 3: gSndShotMiss on a free channel (sea battle: a shot misses). */

void PlayShotMissSound(void)

{
  StartSoundOnFreeChannel((ushort *)gSndShotMiss);
  return;
}


// ===== PlayParrySound @ 0002d23c

/* Supexec'd by PlaySound: sound 7: gSndParry on channel 1.
   ---- C version (sound.c, C_CODE):
   sound 7: gSndParry on channel 1 (melee). */

void PlayParrySound(void)

{
  StartSoundOnChannel1((ushort *)gSndParry);
  return;
}


// ===== PlaySwingSound @ 0002d246

/* Supexec'd by PlaySound: sound 4: gSndSwing on channel 0.
   ---- C version (sound.c, C_CODE):
   sound 4: gSndSwing on channel 0 (melee). */

void PlaySwingSound(void)

{
  StartSoundOnChannel0((ushort *)gSndSwing);
  return;
}


// ===== PlayVolleyDefendersSound @ 0002d250

/* Supexec'd by PlaySound: sound 22: gSndVolleyDefenders on channel 2.
   ---- C version (sound.c, C_CODE):
   sound 22: gSndVolleyDefenders on channel 2 (land battle). */

void PlayVolleyDefendersSound(void)

{
  StartSoundOnChannel2((ushort *)gSndVolleyDefenders);
  return;
}


// ===== PlayVolleyPiratesSound @ 0002d25a

/* Supexec'd by PlaySound: sound 23: gSndVolleyPirates on channel 2.
   ---- C version (sound.c, C_CODE):
   sound 23: gSndVolleyPirates on channel 2 (land battle). */

void PlayVolleyPiratesSound(void)

{
  StartSoundOnChannel2((ushort *)gSndVolleyPirates);
  return;
}


// ===== MakeTune17PlayOnce @ 0002d312

/* Replaces the final FFC0 (restart) opcode of tune 17's three channels with 0 (end), so tune 17
   plays
   once from now on. Called once at the end of InitSystem: during start-up the resource preloader
   loops tune 17
   (PlaySelectedSound(4, 1)); afterwards it is the one-shot promotion fanfare. Never undone.
   ---- C version (sound.c, C_CODE):
   the final FFC0 (restart) of tune 17's channels becomes 0 (end): the start-up loop
   of tune 17 (PlaySelectedSound(4, 1)) is the one-shot promotion fanfare from now on. Called
   once, at the end of InitSystem. */

void MakeTune17PlayOnce(void)

{
  gTune17_ch0_end = 0;
  gTune17_ch1_end = 0;
  gTune17_ch2_end = 0;
  return;
}


// ===== MidiSysHandler @ 0002e430

/* KBDVECS.midisys handler (called by the TOS ACIA interrupt): returns if the MIDI ACIA has no IRQ.
   Receive (TDRE clear): reads MIDI_AciaData and drops it. Transmit (TDRE set): sends
   gMidiQueue[head]
   and advances head mod 30; if the ring is empty writes control 0x95, turning the TX interrupt off.
   ---- C version (mididigi.c, C_CODE):
   the KBDVECS.midisys handler, called by the TOS ACIA interrupt. Nothing unless the
   MIDI ACIA requests an interrupt. A received byte is read and dropped. Transmit empty: the
   next queued byte is sent; with the ring empty the TX interrupt is switched off. */

void MidiSysHandler(void)

{
  short sVar1;
  short sVar2;
  byte bVar3;
  int iVar4;
  
  bVar3 = MIDI_AciaCtrl;
  if ((bVar3 & 0x80) != 0) {
    if ((bVar3 & 2) == 0) {
      bVar3 = MIDI_AciaData;
    }
    else {
      sVar1 = gMidiQueueHead;
      sVar2 = gMidiQueueTail;
      if (sVar1 == sVar2) {
        MIDI_AciaCtrl = 0x95;
      }
      else {
        MIDI_AciaData = gMidiQueue[sVar1];
        iVar4 = sVar1 + 1;
        if (0x1d < iVar4) {
          iVar4 = 0;
        }
        gMidiQueueHead = iVar4;
      }
    }
  }
  return;
}


// ===== MidiSend3 @ 0002e47a

/* Queues the 3 bytes at msg (A0) into gMidiQueue at gMidiQueueTail (mod 30; the tail is never
   compared with the head, so nothing is written outside the ring, but with more than 29 bytes
   pending queued messages are lost) and
   writes control 0xB5 to switch the TX interrupt on; MidiSysHandler then sends them. Saves all
   registers.
   ---- C version (mididigi.c, C_CODE):
   (msg in A0): queues the 3 bytes at msg (a sound channel's status, key, velocity)
   and switches the TX interrupt on; MidiSysHandler then sends them. */

void __saveall MidiSend3(byte *msg)

{
  int iVar1;
  int iVar2;
  
  iVar1 = 2;
  iVar2 = gMidiQueueTail;
  do {
    gMidiQueue[iVar2] = *msg;
    iVar2 = iVar2 + 1;
    if (0x1d < iVar2) {
      iVar2 = 0;
    }
    iVar1 = iVar1 + -1;
    msg = msg + 1;
  } while (iVar1 != -1);
  gMidiQueueTail = iVar2;
  MIDI_AciaCtrl = 0xb5;
  return;
}


// ===== MidiAciaReset @ 0002e4b0

/* Supexec callback: MIDI ACIA master reset (0x03), then 0x95: 31250 baud 8N1, RX interrupt on, TX
   off.
   ---- C version (mididigi.c, C_CODE):
   (Supexec): MIDI ACIA master reset, then 31250 baud 8N1, RX interrupt on, TX off. */

void MidiAciaReset(void)

{
  MIDI_AciaCtrl = 3;
  MIDI_AciaCtrl = 0x95;
  return;
}


// ===== MidiInstall @ 0002e4be

/* Empties the ring (head = tail = 0), Supexec(MidiAciaReset), then gMidiKbdVecs = Kbdvbase(), saves
   midisys in gOldMidiSys and installs MidiSysHandler. Called from the sound driver (0x2CC82).
   ---- C version (mididigi.c, C_CODE):
   empties the ring, resets the ACIA and installs MidiSysHandler as KBDVECS.midisys
   (the old one kept). Called by SoundInit. */

void MidiInstall(void)

{
  gMidiQueueHead = 0;
  gMidiQueueTail = 0;
  Supexec(MidiAciaReset);
  gMidiKbdVecs = Kbdvbase();
  gOldMidiSys = gMidiKbdVecs->midisys;
  gMidiKbdVecs->midisys = MidiSysHandler;
  return;
}


// ===== MidiRemove @ 0002e4fa

/* Supexec(MidiAciaReset) and restores gMidiKbdVecs->midisys = gOldMidiSys. Jumped to by the sound
   driver (0x2CD1A).
   ---- C version (mididigi.c, C_CODE):
   resets the ACIA and restores KBDVECS.midisys. Called by SoundShutdown. */

void MidiRemove(void)

{
  Supexec(MidiAciaReset);
  gMidiKbdVecs->midisys = gOldMidiSys;
  return;
}


// ===== DigiSampleInterrupt @ 0002e518

/* MFP Timer A interrupt (vector 0x134) while a sample plays: if gDigiPtr <= gDigiEnd, takes the
   next
   byte and writes its gDigiVolumeTable triple to PSG registers 8, 9, 10 (movep to 0xFF8800, IPL 7
   around it).
   Past the end: restores gDigiOldTimerA, stops Timer A, reloads TADR 0xCC / TACR 7 (/200: the ~60
   Hz sound
   driver tick), clears gSamplePlaying. Always clears the Timer A in-service bit and returns with
   rte.
   ---- C version (mididigi.c, C_CODE):
   (DigiSampleInterrupt, the part after the register save): one sample. While
   gDigiPtr <= gDigiEnd, the next byte's gDigiVolumeTable triple goes to PSG volumes 8, 9, 10.
   Past the end: the old Timer A vector (the sound tick) back, Timer A stopped and reloaded
   with TADR 0xCC / TACR 7 (60 Hz), gSamplePlaying cleared. The caller (sndvec.s) clears the
   in-service bit and returns with rte. */

void DigiSampleInterrupt(void)

{
  byte bVar1;
  int iVar2;
  long lVar3;
  byte *pbVar4;
  byte *pbVar5;
  
  pbVar4 = gDigiPtr;
  pbVar5 = gDigiEnd;
  if ((long)pbVar5 < (long)pbVar4) {
    gVectors.mfp_timerA = gDigiOldTimerA;
    MFP_TACR = 0;
    MFP_TADR = 0xcc;
    MFP_TACR = 7;
    bVar1 = MFP_ISRA;
    MFP_ISRA = bVar1 & 0xdf;
    gSamplePlaying = false;
  }
  else {
    pbVar4 = gDigiPtr;
    bVar1 = *pbVar4;
    gDigiPtr = pbVar4 + 1;
                    /* D0 = b * 3: &gDigiVolumeTable[b]; the three bytes go to PSG registers 8, 9,
                       10 */
    lVar3 = CONCAT31((int3)(((ulong)gDigiVolumeTable[bVar1][0] << 0x10) >> 8),
                     gDigiVolumeTable[bVar1][1]) + 0x8000900;
                    /* movep.l d1,(0,a1): 0xFF8800 = 8, 0xFF8802 = vol A, 0xFF8804 = 9, 0xFF8806 =
                       vol B;
                       then movep.w: 0xFF8800 = 10, 0xFF8802 = vol C (0xFF8804/6 mirror the
                       select/write registers). */
    PSG_RegSelect = (byte)((ulong)lVar3 >> 0x18);
    PSG_RegWrite = (byte)((ulong)lVar3 >> 0x10);
    PSG_RegSelect2 = (byte)((ulong)lVar3 >> 8);
    PSG_RegWrite2 = (byte)lVar3;
    iVar2 = (int)CONCAT31((int3)((ulong)lVar3 >> 8),gDigiVolumeTable[bVar1][2]) + 0x100;
    PSG_RegSelect = (byte)((uint)iVar2 >> 8);
    PSG_RegWrite = (byte)iVar2;
  }
  bVar1 = MFP_ISRA;
  MFP_ISRA = bVar1 & 0xdf;
  return;
}


// ===== PlayShipHitSample @ 0002e5ae

/* PlaySound(2) via Supexec: gDigiTimerA = 0x140, gSampleShipHit + gSampleCannon (0x33836..0x363C9)
   at 9600 Hz: a broadside hits (either ship).
   Jumps into PlayCannonSampleLow's lea A1 tail.
   ---- C version (mididigi.c, C_CODE):
   sound 2 (Supexec'd by PlaySound): gSampleShipHit and on into gSampleCannon at
   9600 Hz (TACR 1, TADR 64): a broadside hits. */

void PlayShipHitSample(void)

{
  gDigiTimerA = 0x140;
  PlayDigiSample(gSampleShipHit,gSampleCannon + 0x21a4);
  return;
}


// ===== PlayCannonSample @ 0002e5c0

/* PlaySound(1) via Supexec: gDigiTimerA = 0x140, gSampleCannon at 9600 Hz (TADR 64): the player's
   broadside.
   Jumps into PlayCannonSampleLow's lea A0/A1 tail.
   ---- C version (mididigi.c, C_CODE):
   sound 1: gSampleCannon at 9600 Hz: the player's broadside. */

void PlayCannonSample(void)

{
  gDigiTimerA = 0x140;
  PlayDigiSample(gSampleCannon,gSampleCannon + 0x21a4);
  return;
}


// ===== PlayCannonSampleLow @ 0002e5cc

/* PlaySound(0) via Supexec: gDigiTimerA = 0x154, gSampleCannon at 7314 Hz (TADR 84): the enemy's
   broadside.
   ---- C version (mididigi.c, C_CODE):
   (PlayCannonSampleLow), sound 0: gSampleCannon at 7314 Hz (TADR 84): the enemy's
   broadside. */

void PlayCannonSampleLow(void)

{
  gDigiTimerA = 0x154;
  PlayDigiSample(gSampleCannon,gSampleCannon + 0x21a4);
  return;
}


// ===== PlayBlowOpponentSample @ 0002e5e4

/* PlaySound(6) via Supexec: gDigiTimerA = 0x128, gSampleBlowOpponent at 15360 Hz (TADR 40): melee,
   the opponent's blow lands.
   ---- C version (mididigi.c, C_CODE):
   sound 6: gSampleBlowOpponent at 15360 Hz (TADR 40): the opponent's blow lands. */

void PlayBlowOpponentSample(void)

{
  gDigiTimerA = 0x128;
  PlayDigiSample(gSampleBlowOpponent,gSampleBlowOpponent + 0x8bc);
  return;
}


// ===== PlayBlowPlayerSample @ 0002e5fc

/* PlaySound(5) via Supexec: gDigiTimerA = 0x144, gSampleBlowPlayer at 9035 Hz (TADR 68): melee, the
   player's blow lands. Falls through into PlayDigiSample.
   ---- C version (mididigi.c, C_CODE):
   sound 5: gSampleBlowPlayer at 9035 Hz (TADR 68): the player's blow lands. */

void PlayBlowPlayerSample(void)

{
  byte *pbVar1;
  bool bVar2;
  
  gDigiTimerA = 0x144;
  while( true ) {
    bVar2 = gSamplePlaying;
    bVar2 = gSamplePlaying;
    if (bVar2 == false) break;
    pbVar1 = gDigiEnd;
    gDigiPtr = pbVar1;
  }
  gSamplePlaying = true;
  gDigiPtr = gSampleBlowPlayer;
  gDigiEnd = gSampleBlowPlayer + 0x9c6;
  Supexec(StartDigiTimerA);
  return;
}


// ===== PlayDigiSample @ 0002e610

/* Starts a digitised sample: A0 first byte, A1 last byte (inclusive), Timer A setting in
   gDigiTimerA.
   Runs in supervisor mode (called from the Supexec'd starters). If a sample is already playing it
   sets
   gDigiPtr = gDigiEnd and waits until the interrupt has stopped it. Then gSamplePlaying = 0xFF,
   gDigiPtr/gDigiEnd
   = A0/A1, and Supexec(StartDigiTimerA) (already in supervisor mode: XBIOS just calls it).
   ---- C version (mididigi.c, C_CODE):
   (start in A0, end in A1; supervisor mode): starts a sample, gDigiTimerA set by the
   caller. A sample still playing is cut short (gDigiPtr = gDigiEnd until the interrupt has
   stopped it). Then Supexec(StartDigiTimerA). */

void PlayDigiSample(byte *start,byte *end)

{
  byte *pbVar1;
  bool bVar2;
  
  while( true ) {
    bVar2 = gSamplePlaying;
    bVar2 = gSamplePlaying;
    if (bVar2 == false) break;
    pbVar1 = gDigiEnd;
    gDigiPtr = pbVar1;
  }
  gSamplePlaying = true;
  gDigiPtr = start;
  gDigiEnd = end;
  Supexec(StartDigiTimerA);
  return;
}


// ===== StartDigiTimerA @ 0002e646

/* Supexec callback: with interrupts off saves the Timer A vector (0x134) in gDigiOldTimerA and
   installs
   DigiSampleInterrupt, stops Timer A (TACR 0), clears its in-service bit, loads TADR/TACR from
   gDigiTimerA, and
   calls StopAllSounds so the PSG volume registers are free for the sample.
   ---- C version (mididigi.c, C_CODE):
   (Supexec): with the IPL at 7, the Timer A vector -> SndDigiIntr (the old
   one, the sound tick, kept), Timer A stopped, its in-service bit cleared and reloaded from
   gDigiTimerA, and StopAllSounds, so the PSG volumes are free for the sample. */

void StartDigiTimerA(void)

{
  byte bVar1;
  
  gDigiOldTimerA = gVectors.mfp_timerA;
  gVectors.mfp_timerA = DigiSampleInterrupt;
  MFP_TACR = 0;
  bVar1 = MFP_ISRA;
  MFP_ISRA = bVar1 & 0xdf;
  MFP_TADR = (byte)gDigiTimerA;
  MFP_TACR = (byte)(gDigiTimerA >> 8);
  StopAllSounds();
  return;
}


// ===== DrawLineLow @ 0002e686

/* Registers (saves D3-D7/A5; clobbers D0-D2/A0-A2): A5 port; D0/D1 pen h/v, D2/D3 target, then D2 =
   dx, D3 = |dy|; D7 = +-160 line step; A0 screen word, D0 bit (PixelBitIndex). Flat lines: D6
   steps, D5 error, D1..D4 the 4 plane words of the chunk, fp-2 |dy|, fp-4 dx. Steep lines: D4
   steps, D5 error, pixels set in memory. A1/A2 table / patch target while patching.
   4-plane Bresenham line from port->pnLoc to (h, v) (screen coordinates) in port->fgColor (XOR when
   mode bit 1 is set: opcode set colour + 16); patches its own plot opcodes (SMC); leaves the pen at
   (h, v). Same point -> SetPixel; same row -> FillRectLow; otherwise flat (|dy| < dx,
   gLinePlotRegOps) or steep (gPixelPlotOps).
   ---- C version (gfxprim.c, C_CODE):
   draws a line from port->pnLoc to (h, v) (screen coordinates) in
   port->fgColor, XOR when mode bit 1 is set, and leaves the pen at (h, v).
   A single point goes to SetPixel, a horizontal line to FillRectLow; any
   other line is a Bresenham line with the cursor shielded around its
   bounding box: flat (|dy| < dx) or steep, from the left end. */

void DrawLineLow(GrafPort *port,short h,short v)

{
  uint uVar1;
  int iVar3;
  uint fVar20;
  float fVar2;
  int iVar5;
  int iVar6;
  ColorIndex CVar7;
  ulong uVar4;
  uint uVar8;
  short right;
  short sVar10;
  ulong uVar9;
  uint uVar11;
  short bottom;
  short sVar13;
  int iVar14;
  ulong uVar12;
  uint uVar15;
  ulong uVar16;
  uint uVar17;
  int iVar18;
  uint *extraout_A0;
  uint *puVar19;
  uint *puVar20;
  float2 fVar21;
  Rect aRStackY_430 [128];
  
  sVar13 = v;
  sVar10 = h;
                    /* D0/D1 = pen (h, v), D2/D3 = target (h, v); sorted copies for the bounding box
                        */
  iVar5 = (port->pnLoc).h;
  iVar14 = (port->pnLoc).v;
  iVar3 = iVar5;
  right = sVar10;
  if (sVar10 - iVar5 < 0) {
    iVar3 = sVar10;
    right = iVar5;
  }
  iVar5 = iVar14;
  bottom = sVar13;
  if (sVar13 - iVar14 < 0) {
    iVar5 = sVar13;
    bottom = iVar14;
  }
                    /* same row: same point -> SetPixel (A5/D0/D1), otherwise FillRectLow on (D0,
                       D1, D2, D3) and pen := target */
  if (bottom == iVar5) {
    if (right == iVar3) {
      SetPixel(port,iVar3,iVar5);
    }
    else {
      FillRectLow(port,iVar3,iVar5,right,bottom);
      port->pnLoc = _h;
    }
  }
  else {
                    /* ShieldCursor on the bounding box (A0 = sp) */
    ShieldCursor(aRStackY_430 + 0x81);
    iVar5 = (port->pnLoc).h;
    iVar14 = (port->pnLoc).v;
                    /* pen := target; then swap endpoints so the line runs left to right */
    (port->pnLoc).h = sVar10;
    (port->pnLoc).v = sVar13;
    iVar3 = iVar5;
    iVar6 = iVar14;
    if (sVar10 - iVar5 < 0) {
      iVar3 = sVar10;
      sVar10 = iVar5;
      iVar6 = sVar13;
      sVar13 = iVar14;
    }
                    /* D7 = +160 (down) or -160 (up) per row; D2 = dx, D3 = |dy| */
    iVar18 = 0xa0;
    iVar5 = sVar10 - iVar3;
    iVar14 = sVar13 - iVar6;
    if (iVar14 < 0) {
      iVar18 = -0xa0;
      iVar14 = -iVar14;
    }
                    /* PixelBitIndex: A0 = plane-0 word of the start chunk, D0 = bit 15 - (h & 15)
                        */
    fVar21 = (float2)PixelBitIndex(port,iVar3,iVar6);
    fVar2 = (float)fVar21;
    if (iVar14 - iVar5 < 0) {
                    /* flat line (|dy| < dx): D6 = dx steps, D5 = error -(dx + 1) / 2, fp-2 = |dy|,
                       fp-4 = dx */
      iVar3 = -(iVar5 + 1 >> 1);
      CVar7 = port->fgColor;
      if ((port->mode & MODE_XOR) != MODE_NORMAL) {
        CVar7 = CVar7 + 0x10;
      }
      uRam0002e75a = *(undefined4 *)(&gLinePlotRegOps + (int)(CVar7 << 3));
      uRam0002e75e = *(undefined4 *)(&LAB_000302a4 + (int)(CVar7 << 3));
      puVar20 = extraout_A0;
      iVar6 = iVar5;
LAB_0002e750:
      do {
                    /* load the chunk's 4 plane words into D1..D4 (written back when the row or
                       chunk changes) */
        uVar4 = (ulong)*puVar20;
        uVar9 = (ulong)puVar20[1];
        uVar12 = (ulong)puVar20[2];
        puVar19 = puVar20 + 4;
        uVar16 = (ulong)puVar20[3];
        do {
                    /* SMC target: per-plane pixel ops patched per colour (from table 0x302a0) */
          uVar4 = uVar4 | 1LL << ((ulong)fVar2 & 0x1f);
          uVar9 = uVar9 | 1LL << ((ulong)fVar2 & 0x1f);
          uVar12 = uVar12 | 1LL << ((ulong)fVar2 & 0x1f);
          uVar16 = uVar16 | 1LL << ((ulong)fVar2 & 0x1f);
          iVar6 = iVar6 + -1;
          uVar8 = (uint)uVar4;
          uVar11 = (uint)uVar9;
          uVar15 = (uint)uVar12;
          uVar17 = (uint)uVar16;
          if (iVar6 < 0) {
            *puVar20 = uVar8;
            puVar20[1] = uVar11;
            puVar20[2] = uVar15;
            puVar20[3] = uVar17;
            goto LAB_0002e80a;
          }
          iVar3 = iVar14 + iVar3;
          if (-1 < iVar3) {
            *puVar20 = uVar8;
            puVar20[1] = uVar11;
            puVar20[2] = uVar15;
            puVar20[3] = uVar17;
            iVar3 = iVar3 - iVar5;
            puVar19 = (uint *)((long)iVar18 + (long)puVar19);
            uVar8 = SUB42(fVar2,0) - 1;
            fVar2 = (float)(ulong)uVar8;
            if ((int)uVar8 < 0) goto LAB_0002e78e;
            puVar20 = puVar19 + -4;
            goto LAB_0002e750;
          }
          uVar1 = SUB42(fVar2,0) - 1;
          fVar2 = (float)(ulong)uVar1;
        } while (-1 < (int)uVar1);
        *puVar20 = uVar8;
        puVar20[1] = uVar11;
        puVar20[2] = uVar15;
        puVar20[3] = uVar17;
LAB_0002e78e:
        fVar2 = 2.10195e-44;
        puVar20 = puVar19;
      } while( true );
    }
                    /* steep line (|dy| >= dx): D4 = |dy| steps, D5 = error -(|dy| + 1) / 2 */
    iVar3 = -(iVar14 + 1 >> 1);
    CVar7 = port->fgColor;
    if ((port->mode & MODE_XOR) != MODE_NORMAL) {
      CVar7 = CVar7 + 0x10;
    }
    iVar6 = CVar7 << 4;
    uRam0002e7de = *(undefined2 *)(&gPixelPlotOps + iVar6);
    uRam0002e7e0 = *(undefined4 *)(&LAB_000300a2 + iVar6);
    uRam0002e7e4 = *(undefined4 *)(&LAB_000300a6 + iVar6);
    uRam0002e7e8 = *(undefined4 *)(&LAB_000300aa + iVar6);
                    /* byte addressing: A0 + 1 while the bit is in the low byte (D0 < 8) */
    puVar20 = extraout_A0;
    iVar6 = iVar14;
    if (((ulong)fVar2 & 8) == 0) {
      puVar20 = (uint *)((long)extraout_A0 + 1);
    }
    while( true ) {
                    /* SMC target: per-plane pixel ops patched per colour (from table 0x300a0) */
      *(byte *)puVar20 = *(byte *)puVar20 | '\x01' << ((ulong)fVar2 & 7);
      *(byte *)(puVar20 + 1) = *(byte *)(puVar20 + 1) | '\x01' << ((ulong)fVar2 & 7);
      *(byte *)(puVar20 + 2) = *(byte *)(puVar20 + 2) | '\x01' << ((ulong)fVar2 & 7);
      *(byte *)(puVar20 + 3) = *(byte *)(puVar20 + 3) | '\x01' << ((ulong)fVar2 & 7);
      iVar6 = iVar6 + -1;
      if (iVar6 < 0) break;
      iVar3 = iVar5 + iVar3;
      if (-1 < iVar3) {
        iVar3 = iVar3 - iVar14;
        uVar8 = SUB42(fVar2,0) - 1;
        fVar2 = (float)(ulong)uVar8;
        if ((int)uVar8 < 0) {
          puVar20 = (uint *)((long)puVar20 + 7);
          fVar2 = 2.10195e-44;
        }
        else if (uVar8 == 7) {
          puVar20 = (uint *)((long)puVar20 + 1);
        }
      }
      puVar20 = (uint *)((long)iVar18 + (long)puVar20);
    }
LAB_0002e80a:
                    /* UnshieldCursor */
    UnshieldCursor();
  }
  return;
}


// ===== PlotPixel @ 0002e818

/* C entry for SetPixel: plots one pixel at screen (h, v) on port in port->fgColor (XOR if mode bit
   1). Loads A5/D0/D1 and calls SetPixel. Unused in this game (no caller, no pointer).
   ---- C version (gfxprim.c, C_CODE):
   plots the pixel (h, v) (screen coordinates) of port in
   port->fgColor (XOR with mode bit 1). Unused in this game. */

void PlotPixel(GrafPort *port,short h,short v)

{
  SetPixel(port,h,v);
  return;
}


// ===== SetPixel @ 0002e836

/* Registers (no frame, saves nothing; keeps A5 and D3-D7, clobbers D0-D2/A0-A2 through itself and
   the cursor routines): in A5 port, D0.w h, D1.w v (screen coordinates). Shields the cursor with
   the rect (h, v, h, v) passed in A0; PixelBitIndex gives A0 (chunk word) and D0 (bit); A0 + 1 if
   the bit is in the low byte (byte-wide BSET/BCLR, bit mod 8); D1 = (fgColor, + 16 in XOR mode) *
   16; then pea UnshieldCursor / pea gPixelPlotOps + D1 / rts runs the colour's entry in place,
   whose RTS goes to UnshieldCursor, which returns to the caller. Called by DrawLineLow for a
   zero-length line and by PlotPixel.
   ---- C version (gfxprim.c, C_CODE):
   plots the pixel (h, v) (screen coordinates) of port in
   port->fgColor (XOR with mode bit 1), with the cursor shielded around it.
   Called by DrawLineLow for a line of one point (the assembly takes its
   arguments in A5 / D0 / D1). */

void SetPixel(GrafPort *port,short h,short v)

{
  short h_00;
  short v_00;
  Rect r;
  
                    /* push (h, v) twice = Rect (h, v, h, v); A0 = sp for ShieldCursor */
  r.bottom = v;
  r.right = h;
  r.top = v;
  r.left = h;
  ShieldCursor(&r);
  v_00 = r.bottom;
  h_00 = r.right;
  r.right = 2;
  r.bottom = -0x17b2;
                    /* restore D0/D1 = h/v (ShieldCursor clobbers D0-D2) */
                    /* PixelBitIndex: A0 = chunk word, D0 = bit 0..15 */
  PixelBitIndex(port,h_00,v_00);
                    /* bit < 8: A0 + 1 - memory BSET/BCLR work on one byte with the bit number mod 8
                        */
                    /* D1 = (fgColor, + 16 in XOR mode) * 16: offset of the colour's gPixelPlotOps
                       entry */
                    /* push UnshieldCursor, then gPixelPlotOps + D1; RTS jumps into the entry, whose
                       RTS runs UnshieldCursor */
  return;
}


// ===== PixelBitIndex @ 0002e87c

/* Registers (leaf, no frame, saves nothing; clobbers D1): in A5 port, D0.w h, D1.w v (screen
   coordinates); out A0 = port->portBits.baseAddr + gScreenRowOffset[v] + ((h >> 1) & ~7), the
   plane-0 word of h's 16-pixel chunk, and D0 = (15 - h) & 15, the bit of h in that word. Ghidra
   models only the D0 result. No clipping; assumes 160-byte lines. Called (BSR) by DrawLineLow and
   SetPixel. */

uint PixelBitIndex(GrafPort *port,short h,short v)

{
  undefined2 in_D0u;
  
                    /* D1 = gScreenRowOffset[v]: byte offset of line v */
                    /* A0 = port->portBits.baseAddr + line offset */
                    /* A0 += (h >> 1) & ~7: 8 bytes (4 plane words) per 16-pixel chunk */
                    /* D0 = (15 - h) & 15: bit number of h in the plane word (MSB = leftmost pixel)
                        */
  return (uint)(float2)(float)(CONCAT22(in_D0u,0xf - h) & 0xffff000f);
}


// ===== FillRectLow @ 0002e8a2

/* Registers (saves D3-D7/A5; clobbers D0-D2/A0-A2): A5 port, A0 gColourPlanes[fgColor], A1 edge
   masks, A2 screen pointer, D0 first chunk, D6 chunks - 1, D5 line skip, D7 rows - 1, D2 mask, D3
   middle count, D0/D1 merge (old ^ ((old ^ pattern) & mask)); fp-2 right mask, fp-4 left mask.
   Inclusive edges; left/right swapped if reversed but not top/bottom (bottom < top fills the wrong
   rows). Assumes 160-byte lines (gScreenRowOffset).
   Fills the screen rectangle (left, top)-(right, bottom) of port's bitmap with port->fgColor
   (4-plane edge masks 0x371A0 / 0x371C0).
   ---- C version (gfxprim.c, C_CODE):
   fills the rectangle (left, top)-(right, bottom) of port's bitmap
   (screen coordinates, edges included) with port->fgColor, with the cursor
   shielded around the rectangle as passed. left / right are swapped if
   reversed, top / bottom are not: the fill starts at top and covers
   |bottom - top| + 1 rows downwards. */

void FillRectLow(GrafPort *port,short left,short top,short right,short bottom)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  long lVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  uint uVar7;
  int iVar8;
  uint uVar9;
  int iVar10;
  uint *puVar11;
  uint *puVar12;
  uint *puVar13;
  
                    /* A0 = &(left, top, right, bottom) arguments: ShieldCursor takes this Rect in
                       A0 */
  ShieldCursor((Rect *)&left);
                    /* A0 = gColourPlanes[fgColor]: the 4 plane words of the pen colour */
  lVar4 = (long)(int)(port->fgColor << 3);
  puVar11 = (uint *)((long)gColourPlanes[0] + lVar4);
  uVar7 = left;
  uVar9 = right;
  if (right - left < 0) {
    uVar7 = right;
    uVar9 = left;
  }
                    /* fp-2 = gRightEdgeMask[right & 15] (A1 + 0x20), fp-4 = gLeftEdgeMask[left &
                       15] */
  uVar1 = *(uint *)((long)gRightEdgeMask + (long)(int)((uVar9 & 0xf) * 2));
  uVar2 = *(uint *)((long)gLeftEdgeMask + (long)(int)((uVar7 & 0xf) * 2));
  puVar12 = (uint *)((port->portBits).baseAddr +
                    (long)(int)((uVar7 & 0xfff0) >> 1) +
                    (long)*(int *)((long)gScreenRowOffset + (long)(top * 2)));
  iVar3 = (uVar9 >> 4) - (uVar7 >> 4);
                    /* D5 = (19 - chunks) * 8: bytes to the next 160-byte line; D7 = |bottom - top|
                       rows - 1 (starts at top, never swapped) */
  iVar10 = top - bottom;
  if (iVar10 < 0) {
    iVar10 = -iVar10;
  }
  do {
    uVar7 = uVar2;
    if (iVar3 != 0) {
                    /* merge each plane: new = old ^ ((old ^ colour) & mask) */
      *puVar12 = *puVar12 ^ uVar2 & (*puVar12 ^ *puVar11);
      uVar7 = puVar12[1];
      puVar12[1] = uVar7 ^ uVar2 & (uVar7 ^ *(uint *)((long)gColourPlanes[0] + lVar4 + 2));
      uVar7 = puVar12[2];
      puVar13 = puVar12 + 3;
      puVar12[2] = uVar7 ^ uVar2 & (uVar7 ^ *(uint *)((long)gColourPlanes[0] + lVar4 + 4));
      uVar7 = *puVar13;
      puVar12 = puVar12 + 4;
      *puVar13 = uVar7 ^ uVar2 & (uVar7 ^ *(uint *)((long)gColourPlanes[0] + lVar4 + 6));
      iVar8 = iVar3 + -2;
      if (-1 < iVar8) {
        uVar5 = *(undefined4 *)puVar11;
        uVar6 = *(undefined4 *)((long)gColourPlanes[0] + lVar4 + 4);
        do {
          puVar13 = puVar12 + 2;
          *(undefined4 *)puVar12 = uVar5;
          puVar12 = puVar12 + 4;
          *(undefined4 *)puVar13 = uVar6;
          iVar8 = iVar8 + -1;
        } while (iVar8 != -1);
      }
      uVar7 = 0xffff;
    }
    uVar7 = uVar1 & uVar7;
    *puVar12 = *puVar12 ^ uVar7 & (*puVar12 ^ *puVar11);
    uVar9 = puVar12[1];
    puVar12[1] = uVar9 ^ uVar7 & (uVar9 ^ *(uint *)((long)gColourPlanes[0] + lVar4 + 2));
    uVar9 = puVar12[2];
    puVar12[2] = uVar9 ^ uVar7 & (uVar9 ^ *(uint *)((long)gColourPlanes[0] + lVar4 + 4));
    uVar9 = puVar12[3];
    puVar12[3] = uVar9 ^ uVar7 & (uVar9 ^ *(uint *)((long)gColourPlanes[0] + lVar4 + 6));
    puVar12 = (uint *)((long)puVar12 + (long)((0x13 - iVar3) * 8) + 8);
    iVar10 = iVar10 + -1;
  } while (iVar10 != -1);
  UnshieldCursor();
  return;
}


// ===== InvertRectLow @ 0002e9d8

/* Registers (saves D3-D7/A5; clobbers D0-D2/A1-A2, A0 unused): A5 port, A1 edge masks, A2 screen
   pointer, D0 first chunk, D6 chunks - 1, D5 line skip, D7 rows - 1, D2 mask, D3 middle count; fp-2
   right mask, fp-4 left mask. XORs each plane with the mask (middle chunks NOT.L), so colour c -> c
   ^ 15. HideCursor/ShowCursor round it. Inclusive edges; top/bottom not swapped; assumes 160-byte
   lines.
   XOR-inverts the screen rectangle (left, top)-(right, bottom) on all 4 planes of port's bitmap.
   ---- C version (gfxprim.c, C_CODE):
   inverts the rectangle (left, top)-(right, bottom) of port's
   bitmap on all 4 planes (colour c becomes c ^ 15), edges included, with the
   cursor hidden. Like FillRectLow: left / right sorted, top / bottom not. */

void InvertRectLow(GrafPort *port,short left,short top,short right,short bottom)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  ulong *puVar7;
  uint *puVar8;
  ulong *puVar9;
  
                    /* HideCursor: the whole cursor is hidden while inverting (no ShieldCursor) */
  HideCursor();
  uVar4 = left;
  if (right - left < 0) {
    uVar4 = right;
    right = left;
  }
  uVar1 = *(uint *)((long)gRightEdgeMask + (long)(int)((right & 0xfU) * 2));
  uVar2 = *(uint *)((long)gLeftEdgeMask + (long)(int)((uVar4 & 0xf) * 2));
  puVar7 = (ulong *)((port->portBits).baseAddr +
                    (long)(int)((uVar4 & 0xfff0) >> 1) +
                    (long)*(int *)((long)gScreenRowOffset + (long)(top * 2)));
  iVar3 = ((uint)right >> 4) - (uVar4 >> 4);
                    /* D5 = (19 - chunks) * 8: bytes to the next 160-byte line; D7 = |bottom - top|
                       rows - 1 (starts at top, never swapped) */
  iVar6 = top - bottom;
  if (iVar6 < 0) {
    iVar6 = -iVar6;
  }
  do {
    uVar4 = uVar2;
    if (iVar3 != 0) {
                    /* edge chunk: each plane ^= mask (colour c -> c ^ 15 inside the mask) */
      *(uint *)puVar7 = uVar2 ^ *(uint *)puVar7;
      *(uint *)((long)puVar7 + 2) = uVar2 ^ *(uint *)((long)puVar7 + 2);
      puVar8 = (uint *)((long)puVar7 + 6);
      *(uint *)(puVar7 + 1) = uVar2 ^ *(uint *)(puVar7 + 1);
      puVar7 = puVar7 + 2;
      *puVar8 = uVar2 ^ *puVar8;
      iVar5 = iVar3 + -2;
      if (-1 < iVar5) {
        do {
          puVar9 = puVar7 + 1;
                    /* middle chunks: NOT.L x 2 inverts all 4 planes of 16 pixels */
          *puVar7 = ~*puVar7;
          puVar7 = puVar7 + 2;
          *puVar9 = ~*puVar9;
          iVar5 = iVar5 + -1;
        } while (iVar5 != -1);
      }
      uVar4 = 0xffff;
    }
    uVar4 = uVar1 & uVar4;
    *(uint *)puVar7 = uVar4 ^ *(uint *)puVar7;
    *(uint *)((long)puVar7 + 2) = uVar4 ^ *(uint *)((long)puVar7 + 2);
    *(uint *)(puVar7 + 1) = uVar4 ^ *(uint *)(puVar7 + 1);
    *(uint *)((long)puVar7 + 6) = uVar4 ^ *(uint *)((long)puVar7 + 6);
    puVar7 = (ulong *)((long)puVar7 + (long)((0x13 - iVar3) * 8) + 8);
    iVar6 = iVar6 + -1;
  } while (iVar6 != -1);
  ShowCursor();
  return;
}


// ===== DrawText @ 0002eaba

/* Draws len characters of text (len < 0: up to the NUL) in the 8-pixel proportional font (widths
   0x368A0, glyphs 0x369A0) at port->pnLoc in port->fgColor, advancing the pen; mode bit 0 paints
   bkColor behind the glyphs. Unlike the Mac's DrawText it takes the port explicitly.
   ---- C version (gfxprim.c, C_CODE):
   draws len characters of text (len < 0: up to the NUL; a NUL
   always ends it) in the 8-pixel proportional font at port->pnLoc (the
   glyph's top row is pnLoc.v - 6) in port->fgColor, advancing the pen by
   each character's width + 1 and wrapping to 8 rows lower at x 320. Mode
   bit 0 (opaque) paints bkColor behind the glyphs: the character's width +
   1 columns for wide characters (width 8), 8 columns for the others. The
   cursor is hidden meanwhile. A glyph above the screen top is drawn from
   line 0 with its top rows (as the assembly). */

void DrawText(GrafPort *port,char *text,short len)

{
  short *psVar1;
  long lVar2;
  uint extraout_D0u;
  uint uVar3;
  int iVar5;
  long lVar4;
  uint uVar6;
  uint uVar7;
  int iVar8;
  int iVar9;
  ulong uVar10;
  long lVar11;
  uint uVar12;
  int iVar13;
  ulong uVar14;
  int iVar15;
  byte *pbVar16;
  ushort (*pauVar17) [4];
  ushort (*pauVar18) [4];
  uint *puVar19;
  
  uVar14 = 0;
  HideCursor();
  if (len < 0) {
    len = 0x7fff;
  }
  iVar13 = len + -1;
  if (-1 < iVar13) {
    pauVar18 = gColourPlanes;
    lVar2 = (long)(int)(port->fgColor << 3);
    puVar19 = (uint *)((long)gColourPlanes[0] + lVar2);
    uVar3 = extraout_D0u;
    if ((port->mode & MODE_OPAQUE) != MODE_NORMAL) {
      pauVar18 = (ushort (*) [4])((long)gColourPlanes[0] + (long)(int)(port->bkColor << 3));
    }
    do {
      lVar4 = CONCAT31((int3)(((ulong)uVar3 << 0x10) >> 8),*text);
      if (*text == '\0') break;
      uVar14 = CONCAT31((int3)(uVar14 >> 8),gFontWidths[(int)lVar4]);
      if (gFontWidths[(int)lVar4] != 0) {
        iVar15 = (int)uVar14;
        uVar12 = iVar15 + 1;
        uVar14 = (ulong)uVar12;
        pbVar16 = gFontGlyphs[0] + (int)lVar4;
        iVar9 = 7;
        iVar8 = (port->pnLoc).v;
        iVar5 = iVar8 + -6;
        if (iVar5 < 0) {
          iVar9 = iVar8 + 1;
          iVar5 = 0;
        }
        pauVar17 = (ushort (*) [4])
                   ((port->portBits).baseAddr +
                   (long)(int)((port->pnLoc).h >> 1 & 0xfff8) +
                   (long)*(int *)((long)gScreenRowOffset + (long)(iVar5 * 2)));
        if ((port->mode & MODE_OPAQUE) == MODE_NORMAL) {
          pauVar18 = pauVar17;
        }
        uVar6 = (port->pnLoc).h & 0xf;
        if ((int)uVar12 < 9) {
          lVar4 = (ulong)uVar3 << 0x10;
          uVar10 = 0xff;
        }
        else {
          uVar10 = (ulong)(uint)~(-1 << (uVar14 & 0x3f));
          iVar15 = iVar15 + -7;
          lVar4 = CONCAT22(uVar3,iVar15);
          uVar6 = iVar15 + uVar6;
        }
        uVar3 = -(uVar6 - 8);
        iVar8 = (int)lVar4;
        if ((int)uVar3 < 0) {
          lVar11 = uVar10 << (uVar3 + 0x10 & 0x3f);
          do {
            lVar4 = (CONCAT31((int3)((ulong)lVar4 >> 8),*pbVar16) & 0xffff00ff) <<
                    (iVar8 + uVar3 + 0x10 & 0x3f);
            uVar6 = (uint)((ulong)lVar4 >> 0x10);
            uVar7 = (uint)((ulong)lVar11 >> 0x10);
            (*pauVar17)[0] =
                 (*pauVar17)[0] ^
                 uVar7 & ((*pauVar17)[0] ^ (*pauVar18)[0] ^ uVar6 & ((*pauVar18)[0] ^ *puVar19));
            uVar12 = (*pauVar17)[1];
            (*pauVar17)[1] =
                 uVar12 ^ uVar7 & (uVar12 ^ (*pauVar18)[1] ^
                                            uVar6 & ((*pauVar18)[1] ^
                                                    *(uint *)((long)gColourPlanes[0] + lVar2 + 2)));
            uVar12 = (*pauVar17)[2];
            (*pauVar17)[2] =
                 uVar12 ^ uVar7 & (uVar12 ^ (*pauVar18)[2] ^
                                            uVar6 & ((*pauVar18)[2] ^
                                                    *(uint *)((long)gColourPlanes[0] + lVar2 + 4)));
            uVar12 = (*pauVar17)[3];
            (*pauVar17)[3] =
                 uVar12 ^ uVar7 & (uVar12 ^ (*pauVar18)[3] ^
                                            uVar6 & ((*pauVar18)[3] ^
                                                    *(uint *)((long)gColourPlanes[0] + lVar2 + 6)));
            if ((port->mode & MODE_OPAQUE) == MODE_NORMAL) {
              pauVar18 = pauVar18 + 1;
            }
            uVar6 = (uint)lVar4;
            uVar12 = pauVar17[1][0];
            uVar7 = (uint)lVar11;
            pauVar17[1][0] =
                 uVar12 ^ uVar7 & (uVar12 ^ (*pauVar18)[0] ^ uVar6 & ((*pauVar18)[0] ^ *puVar19));
            uVar12 = pauVar17[1][1];
            pauVar17[1][1] =
                 uVar12 ^ uVar7 & (uVar12 ^ (*pauVar18)[1] ^
                                            uVar6 & ((*pauVar18)[1] ^
                                                    *(uint *)((long)gColourPlanes[0] + lVar2 + 2)));
            uVar12 = pauVar17[1][2];
            pauVar17[1][2] =
                 uVar12 ^ uVar7 & (uVar12 ^ (*pauVar18)[2] ^
                                            uVar6 & ((*pauVar18)[2] ^
                                                    *(uint *)((long)gColourPlanes[0] + lVar2 + 4)));
            uVar12 = pauVar17[1][3];
            pauVar17[1][3] =
                 uVar12 ^ uVar7 & (uVar12 ^ (*pauVar18)[3] ^
                                            uVar6 & ((*pauVar18)[3] ^
                                                    *(uint *)((long)gColourPlanes[0] + lVar2 + 6)));
            pbVar16 = pbVar16 + 0x100;
            pauVar17 = pauVar17 + 0x14;
            if ((port->mode & MODE_OPAQUE) == MODE_NORMAL) {
              pauVar18 = pauVar18 + 0x13;
            }
            iVar9 = iVar9 + -1;
          } while (iVar9 != -1);
        }
        else {
          uVar12 = (int)uVar10 << (uVar3 & 0x3f);
          do {
            uVar7 = (uint)*pbVar16 << (iVar8 + uVar3 & 0x3f);
            lVar4 = CONCAT22((int)((ulong)lVar4 >> 0x10),uVar7);
            (*pauVar17)[0] =
                 (*pauVar17)[0] ^
                 uVar12 & ((*pauVar17)[0] ^ (*pauVar18)[0] ^ uVar7 & ((*pauVar18)[0] ^ *puVar19));
            uVar6 = (*pauVar17)[1];
            (*pauVar17)[1] =
                 uVar6 ^ uVar12 & (uVar6 ^ (*pauVar18)[1] ^
                                           uVar7 & ((*pauVar18)[1] ^
                                                   *(uint *)((long)gColourPlanes[0] + lVar2 + 2)));
            uVar6 = (*pauVar17)[2];
            (*pauVar17)[2] =
                 uVar6 ^ uVar12 & (uVar6 ^ (*pauVar18)[2] ^
                                           uVar7 & ((*pauVar18)[2] ^
                                                   *(uint *)((long)gColourPlanes[0] + lVar2 + 4)));
            uVar6 = (*pauVar17)[3];
            (*pauVar17)[3] =
                 uVar6 ^ uVar12 & (uVar6 ^ (*pauVar18)[3] ^
                                           uVar7 & ((*pauVar18)[3] ^
                                                   *(uint *)((long)gColourPlanes[0] + lVar2 + 6)));
            pbVar16 = pbVar16 + 0x100;
            pauVar17 = pauVar17 + 0x14;
            if ((port->mode & MODE_OPAQUE) == MODE_NORMAL) {
              pauVar18 = pauVar18 + 0x14;
            }
            iVar9 = iVar9 + -1;
          } while (iVar9 != -1);
        }
      }
      uVar3 = (uint)((ulong)lVar4 >> 0x10);
      iVar8 = (int)uVar14 + (port->pnLoc).h;
      if (-1 < iVar8 + -0x140) {
        iVar8 = iVar8 + -0x140;
        psVar1 = &(port->pnLoc).v;
        *psVar1 = *psVar1 + 8;
      }
      (port->pnLoc).h = iVar8;
      iVar13 = iVar13 + -1;
      text = text + 1;
    } while (iVar13 != -1);
  }
  ShowCursor();
  return;
}


// ===== CharWidth @ 0002ed24

/* Width of character c in the font width table (0x368A0) + 1; 0 if the character is undefined.
   ---- C version (gfxprim.c, C_CODE):
   the width of character c in pixels, spacing column included
   (font width + 1), 0 for a character the font does not draw. */

short CharWidth(short c)

{
  uint uVar1;
  
  uVar1 = (uint)gFontWidths[c];
  if (gFontWidths[c] != 0) {
    uVar1 = uVar1 + 1;
  }
  return uVar1;
}


// ===== TextWidth @ 0002ed38

/* Named: pixel width of len characters starting at offset
   ---- C version (gfxprim.c, C_CODE):
   the width in pixels of count characters of text from offset
   firstByte (NULs included), as DrawText advances the pen. count is a
   16-bit loop count: -1 counts 65535 characters, as the assembly's dbf. */

short TextWidth(char *text,short firstByte,short byteCount)

{
  char cVar1;
  int iVar2;
  undefined1 uVar3;
  int iVar4;
  char *pcVar5;
  char *pcVar6;
  
  iVar2 = 0;
  iVar4 = 0;
  pcVar6 = text + firstByte;
  while (byteCount = byteCount + -1, byteCount != -1) {
    pcVar5 = pcVar6 + 1;
    cVar1 = *pcVar6;
    uVar3 = (undefined1)((uint)iVar4 >> 8);
    iVar4 = CONCAT11(uVar3,gFontWidths[CONCAT11(uVar3,cVar1)]);
    pcVar6 = pcVar5;
    if (gFontWidths[CONCAT11(uVar3,cVar1)] != 0) {
      iVar4 = iVar4 + 1;
      iVar2 = iVar4 + iVar2;
    }
  }
  return iVar2;
}


// ===== CopyBitsLow @ 0002ed68

/* Registers (saves D3-D7/A3-A4; clobbers D0-D2/A0-A2): A3 src, A4 dst, A0/A1 source/destination
   pointers, A2 edge masks, D1 bit shift src->dst, D2 mask, D3 old dst word / middle count, D4/D5
   source/destination row skip, D6 chunks - 1, D7 height - 1; fp-2 left mask, fp-4 right mask. Uses
   each bitmap's rowBytes; width/height are counts.
   Copies a width x height rectangle between two 4-plane bitmaps, shifting for the bit offset
   between srcH and dstH, with the cursor shielded (ShieldCursor ... UnshieldCursor).
   ---- C version (gfxprim.c, C_CODE):
   copies a width x height rectangle from (srcH, srcV) of src to
   (dstH, dstV) of dst (4-plane bitmaps, each with its own rowBytes),
   shifting each row for the bit offset between srcH and dstH, with the
   cursor shielded (see bug 1.10). The rows are copied top down, the chunks
   left to right, the planes in order, as the assembly: an overlapping copy
   gives the same result. */

void CopyBitsLow(BitMap *src,short srcH,short srcV,BitMap *dst,short dstH,short dstV,short width,
                short height)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  int iVar9;
  int iVar10;
  Ptr pcVar11;
  Ptr pcVar12;
  Ptr pcVar13;
  uint *puVar14;
  uint *puVar15;
  Rect RStack_2c;
  
                    /* BUG (original): compares the low word of src (BitMap *) with the high word of
                       gCursorScreen (pixel address) - never equal, so the destination rect is
                       always used for ShieldCursor */
  RStack_2c.left = srcH;
  RStack_2c.top = srcV;
  if ((int)src != gCursorScreen._0_2_) {
    RStack_2c.left = dstH;
    RStack_2c.top = dstV;
  }
  RStack_2c.right = RStack_2c.left + width;
  RStack_2c.bottom = RStack_2c.top + height;
  ShieldCursor(&RStack_2c);
                    /* A3 = src BitMap, A0 = src->baseAddr + srcV * rowBytes + (srcH >> 1 & ~7) */
  pcVar11 = src->baseAddr + (long)((int)(srcH & 0xfff0U) >> 1) + (long)(srcV * src->rowBytes);
                    /* A4 = dst BitMap, A1 = dst->baseAddr + dstV * rowBytes + (dstH >> 1 & ~7) */
  puVar14 = (uint *)(dst->baseAddr +
                    (long)((int)(dstH & 0xfff0U) >> 1) + (long)(dstV * dst->rowBytes));
  uVar2 = *(uint *)((long)gLeftEdgeMask + (long)(int)((dstH & 0xfU) * 2));
  uVar3 = *(uint *)((long)gRightEdgeMask + (long)(int)(((width + dstH) - 1U & 0xf) * 2));
  iVar4 = ((dstH + width) - 1U >> 4) - ((uint)dstH >> 4);
                    /* D5 / D4 = destination / source row skip = rowBytes - 8 - chunks * 8; D7 =
                       height - 1 */
  iVar5 = dst->rowBytes + -8 + iVar4 * -8;
  iVar6 = src->rowBytes + -8 + iVar4 * -8;
  iVar10 = height + -1;
                    /* D1 = (dstH & 15) - (srcH & 15): bit shift between source and destination */
  uVar7 = (dstH & 0xfU) - (srcH & 0xfU);
  if ((int)uVar7 < 0) {
    uVar7 = -uVar7;
    if (-1 < (int)(uVar7 - 8)) {
      uVar7 = -(uVar7 - 0x10);
      pcVar11 = pcVar11 + 8;
      goto LAB_0002ee5a;
    }
  }
  else {
    if ((int)(uVar7 - 8) < 0) {
LAB_0002ee5a:
      do {
        uVar8 = uVar2;
        if (iVar4 != 0) {
          *puVar14 = *puVar14 ^
                     uVar2 & (*puVar14 ^
                             (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -8),*(undefined2 *)pcVar11)
                                   >> (uVar7 & 0x3f)));
          uVar8 = puVar14[1];
          puVar14[1] = uVar8 ^ uVar2 & (uVar8 ^ (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -6),
                                                                *(undefined2 *)(pcVar11 + 2)) >>
                                                      (uVar7 & 0x3f)));
          uVar8 = puVar14[2];
          pcVar12 = pcVar11 + 6;
          puVar15 = puVar14 + 3;
          puVar14[2] = uVar8 ^ uVar2 & (uVar8 ^ (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -4),
                                                                *(undefined2 *)(pcVar11 + 4)) >>
                                                      (uVar7 & 0x3f)));
          uVar8 = *puVar15;
          pcVar13 = pcVar11 + -2;
          pcVar11 = pcVar11 + 8;
          puVar14 = puVar14 + 4;
          *puVar15 = uVar8 ^ uVar2 & (uVar8 ^ (uint)(CONCAT22(*(undefined2 *)pcVar13,
                                                              *(undefined2 *)pcVar12) >>
                                                    (uVar7 & 0x3f)));
          iVar9 = iVar4 + -2;
          if (-1 < iVar9) {
            do {
              *puVar14 = (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -8),*(undefined2 *)pcVar11) >>
                               (uVar7 & 0x3f));
              puVar14[1] = (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -6),
                                           *(undefined2 *)(pcVar11 + 2)) >> (uVar7 & 0x3f));
              pcVar12 = pcVar11 + 6;
              puVar15 = puVar14 + 3;
              puVar14[2] = (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -4),
                                           *(undefined2 *)(pcVar11 + 4)) >> (uVar7 & 0x3f));
              pcVar13 = pcVar11 + -2;
              pcVar11 = pcVar11 + 8;
              puVar14 = puVar14 + 4;
              *puVar15 = (uint)(CONCAT22(*(undefined2 *)pcVar13,*(undefined2 *)pcVar12) >>
                               (uVar7 & 0x3f));
              iVar9 = iVar9 + -1;
            } while (iVar9 != -1);
          }
          uVar8 = 0xffff;
        }
        uVar8 = uVar3 & uVar8;
        *puVar14 = *puVar14 ^
                   uVar8 & (*puVar14 ^
                           (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -8),*(undefined2 *)pcVar11) >>
                                 (uVar7 & 0x3f)));
        uVar1 = puVar14[1];
        puVar14[1] = uVar1 ^ uVar8 & (uVar1 ^ (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -6),
                                                              *(undefined2 *)(pcVar11 + 2)) >>
                                                    (uVar7 & 0x3f)));
        uVar1 = puVar14[2];
        puVar14[2] = uVar1 ^ uVar8 & (uVar1 ^ (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -4),
                                                              *(undefined2 *)(pcVar11 + 4)) >>
                                                    (uVar7 & 0x3f)));
        uVar1 = puVar14[3];
        puVar14[3] = uVar1 ^ uVar8 & (uVar1 ^ (uint)(CONCAT22(*(undefined2 *)(pcVar11 + -2),
                                                              *(undefined2 *)(pcVar11 + 6)) >>
                                                    (uVar7 & 0x3f)));
        pcVar11 = pcVar11 + (long)iVar6 + 8;
        puVar14 = (uint *)((long)puVar14 + (long)iVar5 + 8);
        iVar10 = iVar10 + -1;
      } while (iVar10 != -1);
      goto LAB_0002f074;
    }
    uVar7 = -(uVar7 - 0x10);
    pcVar11 = pcVar11 + -8;
  }
  do {
    pcVar13 = pcVar11;
    uVar8 = uVar2;
    if (iVar4 != 0) {
      *puVar14 = *puVar14 ^
                 uVar2 & (*puVar14 ^
                         (uint)((ulong)(CONCAT22(*(undefined2 *)pcVar11,*(undefined2 *)(pcVar11 + 8)
                                                ) << (uVar7 & 0x3f)) >> 0x10));
      uVar8 = puVar14[1];
      puVar14[1] = uVar8 ^ uVar2 & (uVar8 ^ (uint)((ulong)(CONCAT22(*(undefined2 *)(pcVar11 + 2),
                                                                    *(undefined2 *)(pcVar11 + 10))
                                                          << (uVar7 & 0x3f)) >> 0x10));
      uVar8 = puVar14[2];
      puVar15 = puVar14 + 3;
      puVar14[2] = uVar8 ^ uVar2 & (uVar8 ^ (uint)((ulong)(CONCAT22(*(undefined2 *)(pcVar11 + 4),
                                                                    *(undefined2 *)(pcVar11 + 0xc))
                                                          << (uVar7 & 0x3f)) >> 0x10));
      uVar8 = *puVar15;
      pcVar13 = pcVar11 + 8;
      puVar14 = puVar14 + 4;
      *puVar15 = uVar8 ^ uVar2 & (uVar8 ^ (uint)((ulong)(CONCAT22(*(undefined2 *)(pcVar11 + 6),
                                                                  *(undefined2 *)(pcVar11 + 0xe)) <<
                                                        (uVar7 & 0x3f)) >> 0x10));
      iVar9 = iVar4 + -2;
      pcVar11 = pcVar13;
      if (-1 < iVar9) {
        do {
          *puVar14 = (uint)((ulong)(CONCAT22(*(undefined2 *)pcVar11,*(undefined2 *)(pcVar11 + 8)) <<
                                   (uVar7 & 0x3f)) >> 0x10);
          puVar14[1] = (uint)((ulong)(CONCAT22(*(undefined2 *)(pcVar11 + 2),
                                               *(undefined2 *)(pcVar11 + 10)) << (uVar7 & 0x3f)) >>
                             0x10);
          puVar15 = puVar14 + 3;
          puVar14[2] = (uint)((ulong)(CONCAT22(*(undefined2 *)(pcVar11 + 4),
                                               *(undefined2 *)(pcVar11 + 0xc)) << (uVar7 & 0x3f)) >>
                             0x10);
          pcVar13 = pcVar11 + 8;
          puVar14 = puVar14 + 4;
          *puVar15 = (uint)((ulong)(CONCAT22(*(undefined2 *)(pcVar11 + 6),
                                             *(undefined2 *)(pcVar11 + 0xe)) << (uVar7 & 0x3f)) >>
                           0x10);
          iVar9 = iVar9 + -1;
          pcVar11 = pcVar13;
        } while (iVar9 != -1);
      }
      uVar8 = 0xffff;
    }
    uVar8 = uVar3 & uVar8;
    *puVar14 = *puVar14 ^
               uVar8 & (*puVar14 ^
                       (uint)((ulong)(CONCAT22(*(undefined2 *)pcVar13,*(undefined2 *)(pcVar13 + 8))
                                     << (uVar7 & 0x3f)) >> 0x10));
    uVar1 = puVar14[1];
    puVar14[1] = uVar1 ^ uVar8 & (uVar1 ^ (uint)((ulong)(CONCAT22(*(undefined2 *)(pcVar13 + 2),
                                                                  *(undefined2 *)(pcVar13 + 10)) <<
                                                        (uVar7 & 0x3f)) >> 0x10));
    uVar1 = puVar14[2];
    puVar14[2] = uVar1 ^ uVar8 & (uVar1 ^ (uint)((ulong)(CONCAT22(*(undefined2 *)(pcVar13 + 4),
                                                                  *(undefined2 *)(pcVar13 + 0xc)) <<
                                                        (uVar7 & 0x3f)) >> 0x10));
    uVar1 = puVar14[3];
    puVar14[3] = uVar1 ^ uVar8 & (uVar1 ^ (uint)((ulong)(CONCAT22(*(undefined2 *)(pcVar13 + 6),
                                                                  *(undefined2 *)(pcVar13 + 0xe)) <<
                                                        (uVar7 & 0x3f)) >> 0x10));
    pcVar11 = pcVar13 + (long)iVar6 + 8;
    puVar14 = (uint *)((long)puVar14 + (long)iVar5 + 8);
    iVar10 = iVar10 + -1;
  } while (iVar10 != -1);
LAB_0002f074:
  RStack_2c.right = 2;
  RStack_2c.bottom = -0xf86;
  UnshieldCursor();
  return;
}


// ===== GetKeys @ 0002f082

/* Mac GetKeys: copies gKeyMap (16 bytes) to *keys.
   Named: copies the 128-bit key-down map 0x381b6 (Mac GetKeys)
   ---- C version (ikbd.c, C_CODE):
   GetKeys (Mac): copies the 128-bit key-down map to *keys. */

void GetKeys(KeyMap *keys)

{
  (*keys)[0] = gKeyMap[0];
  (*keys)[1] = gKeyMap[1];
  (*keys)[2] = gKeyMap[2];
  (*keys)[3] = gKeyMap[3];
  return;
}


// ===== IsKeyInMap @ 0002f096

/* Returns -1 if bit 7 - (key & 7) of byte key >> 3 of *keys is set, else 0. The IKBD handler stores
   scan code k in bit (k & 7) (Mac order), so this tests the mirrored bit: callers flip the low 3
   bits of a scan code first.
   Named: tests one scan-code bit in a key map
   ---- C version (ikbd.c, C_CODE):
   0xFF if bit 7 - (key & 7) of byte key >> 3 of *keys is set, else
   0. The keyboard handler keeps scan code k in bit k & 7, so callers flip the
   low 3 bits of a scan code first. */

short IsKeyInMap(KeyMap *keys,short key)

{
  return (uint)(byte)-((*(byte *)((long)*keys + (long)(int)((uint)key >> 3)) &
                       '\x01' << ((ulong)-((key & 7U) - 7) & 7)) != 0);
}


// ===== IkbdSysHandler @ 0002f0b4

/* Replacement kv->ikbdsys: calls the old TOS handler (gOldIkbdSys) and uses the byte it leaves in
   D0. Skips IKBD packet bytes (gIkbdSkip, lengths from gIkbdPacketLen for headers 0xF6..0xFF).
   Keys, bit 7 = break: Control 0x1D / Alt 0x38 toggle their gModifiers bits on make and break, Caps
   Lock 0x3A on make, Left / Right Shift 0x2A / 0x36 toggle 0x4000 / 0x8000 and keep 0x0200 set
   while either is down; Insert 0x52 / ClrHome 0x47 send gFakeButtonPackets to HandleMousePacket
   (left / right button). Other keys set / clear their gKeyMap bit and post keyDown (3) / keyUp (4)
   with message scan << 8 | ascii. ascii is the code the TOS handler left in D0's upper word; when
   it is 0 or Control is down it comes from gKeytblShift / gKeytblCaps / gKeytblNormal (by
   gModifiers Shift / Caps Lock) instead.
   ---- C version (ikbd.c, C_CODE):
   the C part of the kv->ikbdsys handler IkbdSysVec (ikbdvec.s),
   which first runs the TOS handler: b is what that left in D0, the received
   byte (for a key TOS leaves ASCII << 16 | scan code). Skips the bytes of
   IKBD packets (headers 0xF6..0xFF). Keys (bit 7 = break): Control and Alt
   toggle their gModifiers bit on make and break, Caps Lock on make, the
   Shift keys toggle MOD_LSHIFT / MOD_RSHIFT and keep MOD_SHIFT while either
   is down, Insert / ClrHome act as the left / right mouse button. Other keys
   set or clear their gKeyMap bit and post KEY_DOWN / KEY_UP with the message
   (b's high word) << 16 | scan << 8 | ASCII; the ASCII comes from TOS, or
   from the key tables if TOS gave none or Control is down. */

void IkbdSysHandler(void)

{
  byte *pbVar1;
  undefined1 uVar2;
  ulong uVar3;
  char cVar6;
  uint uVar4;
  int iVar5;
  long lVar7;
  uchar *packet;
  char *pcVar8;
  bool bVar9;
  short eventNum;
  
  uVar3 = (*gOldIkbdSys)();
  if (gIkbdSkip == '\0') {
    if ((byte)uVar3 < 0xf6) {
      if (0xffff < uVar3) {
        uVar3 = uVar3 << 0x10 | uVar3 >> 0x10;
      }
      bVar9 = (uVar3 & 0x80) == 0;
      cVar6 = (char)(uVar3 & 0xffffff7f);
      if (cVar6 == '8') {
        lVar7 = 3;
      }
      else {
        if (cVar6 != '\x1d') {
          if (cVar6 == ':') {
            if (bVar9) {
              gModifiers._0_1_ = gModifiers._0_1_ ^ 4;
              return;
            }
            return;
          }
          if (cVar6 == '*') {
            lVar7 = 6;
          }
          else {
            if (cVar6 != '6') {
              if (cVar6 == 'G') {
                if (bVar9) {
                  packet = gFakeButtonPackets + 2;
                }
                else {
                  packet = gFakeButtonPackets + 3;
                }
              }
              else {
                if (cVar6 != 'R') {
                  iVar5 = (int)(uVar3 & 0xffff007f);
                  uVar4 = ((uint)(uVar3 & 0xffffff7f) & 0xff) >> 3;
                  if (bVar9) {
                    pbVar1 = (byte *)((long)gKeyMap + (long)(int)uVar4);
                    *pbVar1 = *pbVar1 | '\x01' << (uVar3 & 7);
                  }
                  else {
                    pbVar1 = (byte *)((long)gKeyMap + (long)(int)uVar4);
                    *pbVar1 = *pbVar1 & ~('\x01' << (uVar3 & 7));
                  }
                  cVar6 = (char)(uVar3 >> 0x10);
                  if (((gModifiers._0_1_ & 1) != MOD_NONE) || (cVar6 == '\0')) {
                    if ((gModifiers._0_1_ & 2) == MOD_NONE) {
                      if ((gModifiers._0_1_ & 4) == MOD_NONE) {
                        pcVar8 = gKeytblNormal;
                      }
                      else {
                        pcVar8 = gKeytblCaps;
                      }
                    }
                    else {
                      pcVar8 = gKeytblShift;
                    }
                    cVar6 = pcVar8[iVar5];
                  }
                  eventNum = KEY_DOWN;
                  if (!bVar9) {
                    eventNum = KEY_UP;
                  }
                  PostEvent(eventNum,CONCAT31((int3)(CONCAT22((int)((uVar3 & 0xffff007f) >> 0x10),
                                                              iVar5 << 8) >> 8),cVar6));
                  return;
                }
                if (bVar9) {
                  packet = gFakeButtonPackets;
                }
                else {
                  packet = gFakeButtonPackets + 1;
                }
              }
              HandleMousePacket(packet);
              return;
            }
            lVar7 = 7;
          }
          uVar4 = (uint)(byte)gModifiers._0_1_ ^ (uint)(1LL << lVar7);
          uVar2 = (undefined1)uVar4;
          if ((uVar4 & 0xc0) == 0) {
            gModifiers._0_1_ = uVar2 & 0xfd;
            return;
          }
          gModifiers._0_1_ = uVar2 | 2;
          return;
        }
        lVar7 = 0;
      }
      gModifiers._0_1_ = gModifiers._0_1_ ^ '\x01' << lVar7;
      return;
    }
    gIkbdSkip = gIkbdPacketLen[(int)(uint)(byte)((byte)uVar3 + 10)];
  }
  gIkbdSkip = gIkbdSkip + 0xff;
  return;
}


// ===== InstallKeyboardHandler @ 0002f222

/* kv (A0) = Kbdvbase(): gOldIkbdSys = kv->ikbdsys, kv->ikbdsys = IkbdSysHandler; clears gModifiers,
   gKeyMap and gIkbdSkip; Keytbl(-1, -1, -1) (XBIOS 16) -> gKeytblNormal / gKeytblShift /
   gKeytblCaps.
   ---- C version (ikbd.c, C_CODE):
   installs the keyboard handler in kv (Kbdvbase()), clears the
   modifiers, the key map and the packet state and fetches the TOS key
   tables. Returns kv (the assembly takes and returns it in A0). */

KBDVECS * InstallKeyboardHandler(KBDVECS *a0)

{
  KEYTAB *pKVar1;
  
  gOldIkbdSys = a0->ikbdsys;
  a0->ikbdsys = IkbdSysHandler;
  gModifiers = MOD_NONE;
  gKeyMap[0] = 0;
  gKeyMap[1] = 0;
  gKeyMap[2] = 0;
  gKeyMap[3] = 0;
  gIkbdSkip = '\0';
  pKVar1 = Keytbl();
  gKeytblNormal = pKVar1->unshift;
  gKeytblShift = pKVar1->shift;
  gKeytblCaps = pKVar1->capslock;
  return a0;
}


// ===== RemoveKeyboardHandler @ 0002f278

/* kv (A0): kv->ikbdsys = gOldIkbdSys.
   ---- C version (ikbd.c, C_CODE):
   puts the TOS keyboard handler back into kv. Returns kv (A0 in
   the assembly). */

KBDVECS * RemoveKeyboardHandler(KBDVECS *kv)

{
  kv->ikbdsys = gOldIkbdSys;
  return kv;
}


// ===== VblMouseHandler @ 0002f28c

/* VBL queue routine (installed by InstallVblHandler): gVblCount++; when gMouseKeysEnabled the arrow
   keys move the mouse (MoveCursorByKeys). If SetMousePosition queued a position (gMouseSetPending)
   it becomes gMousePos, else gMousePos += gMouseDelta clamped to 0..319 / 0..199 (only when
   something moved or the cursor animates). Animated cursors (gCursorAnimate) swap gCursors[2] <->
   [3] / [4] <-> [5] every 4 VBLs (gCursorAnimNext). Clears gMouseDelta and, unless the cursor is
   hidden, redraws it (RestoreUnderCursor, SaveUnderCursor, DrawMouseCursor).
   ---- C version (ikbd.c, C_CODE):
   the VBL queue routine. Counts the VBL, lets the arrow keys move
   the mouse when gMouseKeysEnabled, then takes a position queued by
   SetMousePosition, or adds gMouseDelta to gMousePos (clamped to the screen)
   when the mouse moved or the cursor is animated (the hourglass frames flip
   every 4 VBLs). Then gMouseDelta is cleared and, unless the cursor is
   hidden, the cursor is redrawn there. */

void VblMouseHandler(void)

{
  long lVar1;
  ulong uVar2;
  uint x;
  uint y;
  
  lVar1 = gVblCount;
  gVblCount = lVar1 + 1;
  if (gMouseKeysEnabled != 0) {
    MoveCursorByKeys();
  }
  if (gMouseSetPending == 0) {
    if (gCursorAnimate == 0) {
      if (gMouseDelta == (Point)0x0) {
        return;
      }
    }
    else {
      uVar2 = gVblCount;
      if ((ulong)gCursorAnimNext <= uVar2) {
        if (gCursor == gCursors + 4) {
          gCursor = gCursors + 5;
        }
        else if (gCursor == gCursors + 5) {
          gCursor = gCursors + 4;
        }
        else if (gCursor == gCursors + 2) {
          gCursor = gCursors + 3;
        }
        else {
          gCursor = gCursors + 2;
        }
        lVar1 = gVblCount;
        gCursorAnimNext = lVar1 + 4;
      }
    }
    x = gMouseDelta.h + gMousePos.h;
    if ((long)((ulong)x << 0x10) < 0) {
      x = 0;
    }
    if (-1 < (int)(x - 0x140)) {
      x = 319;
    }
    y = gMouseDelta.v + gMousePos.v;
    if ((long)((ulong)y << 0x10) < 0) {
      y = 0;
    }
    if (-1 < (int)(y - 200)) {
      y = 199;
    }
    gMousePos.h = x;
    gMousePos.v = y;
  }
  else {
    gMousePos = gMouseSetPos;
    y = gMouseSetPos.v;
    x = gMouseSetPos.h;
    gMouseSetPending = 0;
  }
  gMouseDelta.h = 0;
  gMouseDelta.v = 0;
  if (gCursorHideLevel == 0) {
    RestoreUnderCursor();
    SaveUnderCursor(x,y);
    DrawMouseCursor(x,y);
  }
  return;
}


// ===== MoveCursorByKeys @ 0002f3ba

/* Arrow keys (gKeyMap scan codes 0x48 up, 0x4B left, 0x4D right, 0x50 down) add to gMouseDelta: 3
   px horizontally / 2 px vertically per VBL, 1 px with Shift.
   Named: moves the mouse position 0x381e2/e4 with the cursor keys (slower with modifier bit 2)
   ---- C version (ikbd.c, C_CODE):
   the arrow keys (scan codes 0x48 up, 0x4B left, 0x4D right, 0x50
   down) add to gMouseDelta: 3 pixels across and 2 down per VBL, 1 with
   Shift. */

void MoveCursorByKeys(void)

{
  if ((gModifiers._0_1_ & 2) == MOD_NONE) {
    if ((gKeyMap[2]._1_1_ & 1) != 0) {
      gMouseDelta.v = gMouseDelta.v + -2;
    }
    if ((gKeyMap[2]._1_1_ & 8) != 0) {
      gMouseDelta.h = gMouseDelta.h + -3;
    }
    if ((gKeyMap[2]._1_1_ & 0x20) != 0) {
      gMouseDelta.h = gMouseDelta.h + 3;
    }
    if ((gKeyMap[2]._2_1_ & 1) != 0) {
      gMouseDelta.v = gMouseDelta.v + 2;
    }
  }
  else {
    if ((gKeyMap[2]._1_1_ & 1) != 0) {
      gMouseDelta.v = gMouseDelta.v + -1;
    }
    if ((gKeyMap[2]._1_1_ & 8) != 0) {
      gMouseDelta.h = gMouseDelta.h + -1;
    }
    if ((gKeyMap[2]._1_1_ & 0x20) != 0) {
      gMouseDelta.h = gMouseDelta.h + 1;
    }
    if ((gKeyMap[2]._2_1_ & 1) != 0) {
      gMouseDelta.v = gMouseDelta.v + 1;
    }
  }
  return;
}


// ===== DrawMouseCursor @ 0002f442

/* Draws the mouse cursor image with its hotspot at (x, y); x, y in D1, D2.
   ---- C version (ikbd.c, C_CODE):
   draws the cursor gCursor into gCursorScreen with its hot spot at
   (x, y): 20 rows (clipped at the top and bottom of the screen) of 1 or 2
   chunks, the image where the mask is set; the edge masks clip it at the
   left and right of the screen. (The assembly takes x, y in D1 / D2.) */

void DrawMouseCursor(short x,short y)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  int iVar5;
  ulong uVar4;
  uint uVar6;
  int iVar7;
  int rowsLeft;
  uint *screen;
  Cursor *pCVar8;
  Cursor *pCVar9;
  ushort *puVar10;
  ushort *puVar11;
  ushort *puVar12;
  ushort leftMask;
  ushort rightMask;
  
  puVar10 = gCursor->mask;
  uVar2 = x - gCursor->hotH;
  iVar5 = y - gCursor->hotV;
  rowsLeft = 0x13;
  if (iVar5 < 0) {
    rowsLeft = iVar5 + 0x13;
    puVar10 = (ushort *)((long)(iVar5 * -2) + (long)puVar10);
    iVar3 = iVar5 * -8;
    iVar5 = 0;
    pCVar9 = (Cursor *)((long)gCursor->image[0] + (long)iVar3);
  }
  else {
    pCVar9 = gCursor;
    if (-1 < iVar5 + -0xb4) {
      rowsLeft = 0x13 - (iVar5 + -0xb4);
    }
  }
  leftMask = 0xffff;
  rightMask = 0xffff;
  if ((int)uVar2 < 0) {
    leftMask = *(ushort *)((long)gLeftEdgeMask + (long)(int)(uVar2 * -2));
  }
  else if (-1 < (int)(uVar2 - 0x130)) {
    rightMask = *(ushort *)((long)gRightEdgeMask + (long)(int)((uVar2 - 0x13f) * -2));
  }
  screen = (uint *)(gCursorScreen +
                   (long)((int)(uVar2 & 0xfff0) >> 1) +
                   (long)*(int *)((long)gScreenRowOffset + (long)(iVar5 * 2)));
  iVar5 = ((int)(uVar2 + 0xf) >> 4) - ((int)uVar2 >> 4);
  iVar3 = (0x13 - iVar5) * 8;
  uVar2 = uVar2 & 0xf;
  if ((int)(uVar2 - 8) < 0) {
    do {
      puVar11 = puVar10 + 1;
      uVar6 = *puVar10;
      uVar4 = (ulong)(leftMask & uVar6);
      pCVar8 = pCVar9;
      puVar10 = puVar11;
      iVar7 = iVar5;
      if (iVar5 == 0) {
        uVar4 = (ulong)(rightMask & leftMask & uVar6);
      }
      while( true ) {
        uVar6 = (uint)(uVar4 >> uVar2);
        if (uVar6 != 0) {
          *screen = *screen ^ uVar6 & (*screen ^
                                      (uint)(CONCAT22(pCVar8[-1].mask[0x12],pCVar8->image[0][0]) >>
                                            uVar2));
          uVar1 = screen[1];
          screen[1] = uVar1 ^ uVar6 & (uVar1 ^ (uint)(CONCAT22(pCVar8[-1].mask[0x13],
                                                               pCVar8->image[0][1]) >> uVar2));
          uVar1 = screen[2];
          screen[2] = uVar1 ^ uVar6 & (uVar1 ^ (uint)(CONCAT22(pCVar8[-1].hotH,pCVar8->image[0][2])
                                                     >> uVar2));
          uVar1 = screen[3];
          screen[3] = uVar1 ^ uVar6 & (uVar1 ^ (uint)(CONCAT22(pCVar8[-1].hotV,pCVar8->image[0][3])
                                                     >> uVar2));
        }
        pCVar9 = (Cursor *)(pCVar8->image + 1);
        screen = screen + 4;
        iVar7 = iVar7 + -1;
        if (iVar7 == -1) break;
        puVar11 = puVar10 + -1;
        puVar12 = puVar10 + 1;
        uVar4 = CONCAT22(*puVar11,*puVar10);
        pCVar8 = pCVar9;
        puVar10 = puVar12;
        if (iVar7 == 0) {
          uVar4 = (ulong)(rightMask & *puVar11) << 0x10;
        }
      }
      screen = (uint *)((long)iVar3 + (long)screen);
      if (uVar2 != 0) {
        puVar10 = puVar10 + -1;
        pCVar9 = pCVar8;
      }
      rowsLeft = rowsLeft + -1;
    } while (rowsLeft != -1);
    return;
  }
  uVar2 = -(uVar2 - 0x10);
LAB_0002f500:
  pCVar9 = (Cursor *)(pCVar9[-1].mask + 0x12);
  uVar4 = (ulong)(*puVar10 & leftMask);
  iVar7 = iVar5;
  if (iVar5 == 0) {
    uVar4 = (ulong)(rightMask & *puVar10 & leftMask);
  }
  do {
    uVar4 = (uVar4 << (uVar2 & 0x3f)) >> 0x10;
    puVar11 = puVar10;
    while( true ) {
      uVar6 = (uint)uVar4;
      if (uVar6 != 0) {
        *screen = *screen ^ uVar6 & (*screen ^
                                    (uint)((ulong)(CONCAT22(pCVar9->image[0][0],pCVar9->image[1][0])
                                                  << (uVar2 & 0x3f)) >> 0x10));
        uVar1 = screen[1];
        screen[1] = uVar1 ^ uVar6 & (uVar1 ^ (uint)((ulong)(CONCAT22(pCVar9->image[0][1],
                                                                     pCVar9->image[1][1]) <<
                                                           (uVar2 & 0x3f)) >> 0x10));
        uVar1 = screen[2];
        screen[2] = uVar1 ^ uVar6 & (uVar1 ^ (uint)((ulong)(CONCAT22(pCVar9->image[0][2],
                                                                     pCVar9->image[1][2]) <<
                                                           (uVar2 & 0x3f)) >> 0x10));
        uVar1 = screen[3];
        screen[3] = uVar1 ^ uVar6 & (uVar1 ^ (uint)((ulong)(CONCAT22(pCVar9->image[0][3],
                                                                     pCVar9->image[1][3]) <<
                                                           (uVar2 & 0x3f)) >> 0x10));
      }
      pCVar9 = (Cursor *)(pCVar9->image + 1);
      screen = screen + 4;
      iVar7 = iVar7 + -1;
      if (iVar7 == -1) {
        screen = (uint *)((long)iVar3 + (long)screen);
        rowsLeft = rowsLeft + -1;
        puVar10 = puVar11;
        if (rowsLeft == -1) {
          return;
        }
        goto LAB_0002f500;
      }
      puVar10 = puVar11 + 1;
      if (iVar7 != 0) break;
      uVar4 = (ulong)((rightMask & *puVar11) << (uVar2 & 0x3f));
      puVar11 = puVar10;
    }
    uVar4 = CONCAT22(*puVar11,*puVar10);
  } while( true );
}


// ===== SaveUnderCursor @ 0002f638

/* Sets gCursorTopLeft = (x, y) - hotspot and copies the screen there into gCursorSaveBuf: 2 x
   16-pixel chunks (16 bytes) per row, 1 chunk at the left/right edge, up to 20 rows clipped to the
   screen; x, y in D1, D2.
   ---- C version (ikbd.c, C_CODE):
   gCursorTopLeft = (x, y) - the hot spot, and copies the screen
   there into gCursorSaveBuf: 2 chunks (16 bytes) per row, 1 at the left or
   right screen edge, up to 20 rows clipped to the screen. (The assembly
   takes x, y in D1 / D2.) */

void SaveUnderCursor(short x,short y)

{
  uint uVar1;
  int iVar2;
  ushort *puVar3;
  ushort *puVar4;
  Ptr pcVar5;
  
  gCursorTopLeft.h = x - gCursor->hotH;
  gCursorTopLeft.v = y - gCursor->hotV;
  uVar1 = 0x14;
  if (gCursorTopLeft.v < 0) {
    uVar1 = gCursorTopLeft.v + 0x14;
    iVar2 = 0;
  }
  else {
    iVar2 = gCursorTopLeft.v;
    if (-1 < gCursorTopLeft.v + -0xb4) {
      uVar1 = 0x14 - (gCursorTopLeft.v + -0xb4);
    }
  }
  puVar3 = gCursorSaveBuf;
  pcVar5 = gCursorScreen + *(int *)((long)gScreenRowOffset + (long)(iVar2 * 2));
  if (gCursorTopLeft.h < 0) {
    pcVar5 = pcVar5 + 8;
  }
  pcVar5 = pcVar5 + (int)(gCursorTopLeft.h >> 1 & 0xfff8);
  iVar2 = (int)uVar1 >> 1;
  if ((gCursorTopLeft.h < 0) || (-1 < gCursorTopLeft.h + -0x130)) {
    if ((uVar1 & 1) == 0) goto LAB_0002f6dc;
    while( true ) {
      puVar4 = puVar3 + 2;
      *(undefined4 *)puVar3 = *(undefined4 *)pcVar5;
      puVar3 = puVar3 + 4;
      *(undefined4 *)puVar4 = *(undefined4 *)(pcVar5 + 4);
      pcVar5 = pcVar5 + 0xa0;
LAB_0002f6dc:
      iVar2 = iVar2 + -1;
      if (iVar2 == -1) break;
      puVar4 = puVar3 + 2;
      *(undefined4 *)puVar3 = *(undefined4 *)pcVar5;
      puVar3 = puVar3 + 4;
      *(undefined4 *)puVar4 = *(undefined4 *)(pcVar5 + 4);
      pcVar5 = pcVar5 + 0xa0;
    }
    return;
  }
  if ((uVar1 & 1) == 0) goto LAB_0002f6bc;
  while( true ) {
    *(undefined4 *)puVar3 = *(undefined4 *)pcVar5;
    *(undefined4 *)(puVar3 + 2) = *(undefined4 *)(pcVar5 + 4);
    puVar4 = puVar3 + 6;
    *(undefined4 *)(puVar3 + 4) = *(undefined4 *)(pcVar5 + 8);
    puVar3 = puVar3 + 8;
    *(undefined4 *)puVar4 = *(undefined4 *)(pcVar5 + 0xc);
    pcVar5 = pcVar5 + 0xa0;
LAB_0002f6bc:
    iVar2 = iVar2 + -1;
    if (iVar2 == -1) break;
    *(undefined4 *)puVar3 = *(undefined4 *)pcVar5;
    *(undefined4 *)(puVar3 + 2) = *(undefined4 *)(pcVar5 + 4);
    puVar4 = puVar3 + 6;
    *(undefined4 *)(puVar3 + 4) = *(undefined4 *)(pcVar5 + 8);
    puVar3 = puVar3 + 8;
    *(undefined4 *)puVar4 = *(undefined4 *)(pcVar5 + 0xc);
    pcVar5 = pcVar5 + 0xa0;
  }
  return;
}


// ===== RestoreUnderCursor @ 0002f6e6

/* Copies gCursorSaveBuf back to the screen at (gCursorTopLeft.h & ~15, gCursorTopLeft.v): 2 chunks
   (16 bytes) per row, 1 chunk at the left/right edge, up to 20 rows clipped to the screen - the
   reverse of SaveUnderCursor.
   ---- C version (ikbd.c, C_CODE):
   copies gCursorSaveBuf back to the screen at gCursorTopLeft (the
   reverse of SaveUnderCursor): erases the cursor. */

void RestoreUnderCursor(void)

{
  uint uVar1;
  int iVar2;
  ushort *puVar3;
  ushort *puVar4;
  Ptr pcVar5;
  
  uVar1 = 0x14;
  if (gCursorTopLeft.v < 0) {
    uVar1 = gCursorTopLeft.v + 0x14;
    iVar2 = 0;
  }
  else {
    iVar2 = gCursorTopLeft.v;
    if (-1 < gCursorTopLeft.v + -0xb4) {
      uVar1 = 0x14 - (gCursorTopLeft.v + -0xb4);
    }
  }
  puVar3 = gCursorSaveBuf;
  pcVar5 = gCursorScreen + *(int *)((long)gScreenRowOffset + (long)(iVar2 * 2));
  if (gCursorTopLeft.h < 0) {
    pcVar5 = pcVar5 + 8;
  }
  pcVar5 = pcVar5 + (int)(gCursorTopLeft.h >> 1 & 0xfff8);
  iVar2 = (int)uVar1 >> 1;
  if ((gCursorTopLeft.h < 0) || (-1 < gCursorTopLeft.h + -0x130)) {
    if ((uVar1 & 1) == 0) goto LAB_0002f77c;
    while( true ) {
      puVar4 = puVar3 + 2;
      *(undefined4 *)pcVar5 = *(undefined4 *)puVar3;
      puVar3 = puVar3 + 4;
      *(undefined4 *)(pcVar5 + 4) = *(undefined4 *)puVar4;
      pcVar5 = pcVar5 + 0xa0;
LAB_0002f77c:
      iVar2 = iVar2 + -1;
      if (iVar2 == -1) break;
      puVar4 = puVar3 + 2;
      *(undefined4 *)pcVar5 = *(undefined4 *)puVar3;
      puVar3 = puVar3 + 4;
      *(undefined4 *)(pcVar5 + 4) = *(undefined4 *)puVar4;
      pcVar5 = pcVar5 + 0xa0;
    }
    return;
  }
  if ((uVar1 & 1) == 0) goto LAB_0002f75c;
  while( true ) {
    *(undefined4 *)pcVar5 = *(undefined4 *)puVar3;
    *(undefined4 *)(pcVar5 + 4) = *(undefined4 *)(puVar3 + 2);
    puVar4 = puVar3 + 6;
    *(undefined4 *)(pcVar5 + 8) = *(undefined4 *)(puVar3 + 4);
    puVar3 = puVar3 + 8;
    *(undefined4 *)(pcVar5 + 0xc) = *(undefined4 *)puVar4;
    pcVar5 = pcVar5 + 0xa0;
LAB_0002f75c:
    iVar2 = iVar2 + -1;
    if (iVar2 == -1) break;
    *(undefined4 *)pcVar5 = *(undefined4 *)puVar3;
    *(undefined4 *)(pcVar5 + 4) = *(undefined4 *)(puVar3 + 2);
    puVar4 = puVar3 + 6;
    *(undefined4 *)(pcVar5 + 8) = *(undefined4 *)(puVar3 + 4);
    puVar3 = puVar3 + 8;
    *(undefined4 *)(pcVar5 + 0xc) = *(undefined4 *)puVar4;
    pcVar5 = pcVar5 + 0xa0;
  }
  return;
}


// ===== HandleMousePacket @ 0002f786

/* kv->mousevec (installed at 0x2f85e) and the target of Insert / ClrHome. packet[0] with bit 7 set:
   a relative mouse packet, packet[1] / packet[2] added to gMouseDelta.h / gMouseDelta.v. The button
   bits (or a fake packet: 0x0A left down, 0x02 left up, 0x09 right down, 0x01 right up) update
   gMouseButtons; a left change posts mouseDown (1) / mouseUp (2) and sets / clears MOD_BUTTON_DOWN,
   a right change posts event 12 / 13.
   ---- C version (ikbd.c, C_CODE):
   the C part of the kv->mousevec handler MousePacketVec (ikbdvec.s)
   and the target of Insert / ClrHome. A relative mouse packet (header bit 7)
   adds its motion to gMouseDelta; its button bits, or those of a fake packet
   (0x0A left down, 0x02 left up, 0x09 right down, 0x01 right up), update
   gMouseButtons. A change posts RIGHT_DOWN / RIGHT_UP for the right button
   or else MOUSE_DOWN / MOUSE_UP (and sets / clears MOD_BUTTON_DOWN) for the
   left; when both change in one packet only the right one is posted. */

void HandleMousePacket(uchar *packet)

{
  byte bVar1;
  uint uVar2;
  EventModifiers EVar3;
  uint uVar4;
  short eventNum;
  
  bVar1 = *packet;
  uVar4 = (uint)bVar1;
  if ((bVar1 & 0x80) == 0) {
    if ((bVar1 & 8) == 0) {
      if ((bVar1 & 1) == 0) {
        uVar4 = gMouseButtons & 0xfffd;
      }
      else {
        uVar4 = gMouseButtons & 0xfffe;
      }
    }
    else if ((bVar1 & 1) == 0) {
      uVar4 = gMouseButtons | 2;
    }
    else {
      uVar4 = gMouseButtons | 1;
    }
  }
  else {
    gMouseDelta.h = (char)packet[1] + gMouseDelta.h;
    gMouseDelta.v = (char)packet[2] + gMouseDelta.v;
  }
  uVar2 = uVar4 & 3 ^ gMouseButtons;
  if (uVar2 != 0) {
    if ((uVar2 & 1) == 0) {
      eventNum = MOUSE_DOWN;
      EVar3 = gModifiers | MOD_BUTTON_DOWN;
      if ((uVar4 & 2) == 0) {
        eventNum = MOUSE_UP;
        EVar3 = gModifiers & ~MOD_BUTTON_DOWN;
      }
    }
    else {
      eventNum = RIGHT_DOWN;
      EVar3 = gModifiers;
      if ((uVar4 & 1) == 0) {
        eventNum = RIGHT_UP;
      }
    }
    gModifiers = EVar3;
    gMouseButtons = uVar4 & 3;
    PostEvent(eventNum,0);
  }
  return;
}


// ===== HandleJoystickPacket @ 0002f824

/* kv->joyvec: gJoystick = packet[2] (joystick 1: bits 0-3 directions, bit 7 fire) and PostEvent(14,
   state).
   ---- C version (ikbd.c, C_CODE):
   the C part of the kv->joyvec handler JoyPacketVec (ikbdvec.s):
   gJoystick = packet[2] (joystick 1: bits 0-3 the directions, bit 7 fire),
   posted as event 14. */

void HandleJoystickPacket(uchar *packet)

{
  gJoystick = (short)packet[2];
  PostEvent(0xe,(ulong)packet[2]);
  return;
}


// ===== InitMouseDriver @ 0002f840

/* kv = Kbdvbase(): joyvec -> HandleJoystickPacket (old in gOldJoyVec), mousevec ->
   HandleMousePacket (old in gOldMouseVec), InstallKeyboardHandler(kv) (kv kept in gKbdVecs);
   gCursorScreen = screen, gCursor = c; clears the counters and mouse state, hide level 1;
   Supexec(InstallVblHandler).
   Named: hooks joyvec/mousevec, installs the keyboard handler, sets screen + cursor, clears mouse
   state and VBL counter
   ---- C version (ikbd.c, C_CODE):
   hooks joyvec, mousevec and the keyboard handler (InstallKeyboard-
   Handler), sets the cursor's screen and image, clears the counters and the
   mouse state with the cursor hidden (level 1) and puts VblMouseHandler into
   the VBL queue (Supexec). */

void InitMouseDriver(Ptr screen,Cursor *c)

{
  KBDVECS *a0;
  
  a0 = Kbdvbase();
  gOldJoyVec = a0->joyvec;
  a0->joyvec = HandleJoystickPacket;
  gOldMouseVec = a0->mousevec;
  a0->mousevec = HandleMousePacket;
  gKbdVecs = InstallKeyboardHandler(a0);
  gCursorScreen = screen;
  gCursor = c;
  gVblCount = 0;
  gMouseDelta.h = 0;
  gMouseDelta.v = 0;
  gMousePos.h = 0;
  gMousePos.v = 0;
  gCursorTopLeft.h = 0;
  gCursorTopLeft.v = 0;
  gMouseButtons = 0;
  gJoystick = 0;
  gMouseSetPending = 0;
  gMouseKeysEnabled = 0;
  gCursorAnimate = 0;
  gCursorShielded.shielded = 0;
  gCursorShielded.pad = 0;
  gCursorAnimNext = 0;
  gCursorHideLevel = 1;
  Supexec(InstallVblHandler);
  return;
}


// ===== InstallVblHandler @ 0002f8e4

/* Supervisor (Supexec): puts VblMouseHandler into the first empty slot of the TOS VBL queue
   (_vblqueue, nvbls slots) and remembers it in gVblSlot.
   ---- C version (ikbd.c, C_CODE):
   (supervisor, Supexec): puts VblMouseHandler into the first empty
   slot of the TOS VBL queue and remembers the slot. Like the assembly's dbf
   it looks at nvbls + 1 slots. */

void InstallVblHandler(void)

{
  short count;
  void **queue;
  
  count = nvbls;
  queue = _vblqueue;
  do {
    if (*queue == (void *)0x0) {
      *queue = VblMouseHandler;
      gVblSlot = queue;
      return;
    }
    queue = queue + 1;
    count = count + -1;
  } while (count != -1);
  return;
}


// ===== RemoveMouseDriver @ 0002f908

/* Supexec(RemoveVblHandler), HideCursor, RemoveKeyboardHandler(gKbdVecs); restores kv->joyvec /
   kv->mousevec (kv still in A0 from RemoveKeyboardHandler).
   Named: hides the cursor and restores the keyboard/mouse/joystick vectors
   ---- C version (ikbd.c, C_CODE):
   takes VblMouseHandler out of the VBL queue, hides the cursor and
   puts the TOS keyboard, mouse and joystick handlers back. */

void RemoveMouseDriver(void)

{
  KBDVECS *pKVar1;
  
  Supexec(RemoveVblHandler);
  HideCursor();
  pKVar1 = RemoveKeyboardHandler(gKbdVecs);
  pKVar1->joyvec = gOldJoyVec;
  pKVar1->mousevec = gOldMouseVec;
  return;
}


// ===== RemoveVblHandler @ 0002f93e

/* Supervisor (Supexec): *gVblSlot = 0.
   ---- C version (ikbd.c, C_CODE):
   (supervisor, Supexec): clears the VBL queue slot of VblMouseHandler. */

void RemoveVblHandler(void)

{
  *gVblSlot = (void *)0x0;
  return;
}


// ===== HideCursor @ 0002f948

/* Increments gCursorHideLevel; the first hide (0 -> 1) erases the cursor (RestoreUnderCursor).
   ---- C version (ikbd.c, C_CODE):
   one more level of hiding; the first (0 -> 1) erases the cursor.
   The level is raised before, so the VBL handler no longer draws. */

void HideCursor(void)

{
  int iVar1;
  bool bVar2;
  
  iVar1 = gCursorHideLevel + 1;
  bVar2 = gCursorHideLevel == 0;
  gCursorHideLevel = iVar1;
  if (bVar2) {
    RestoreUnderCursor();
  }
  return;
}


// ===== ShowCursor @ 0002f966

/* Registers (no inputs, empty frame, saves nothing; changes only D0 unless it redraws, then
   clobbers D0-D2/A0-A2): D0 = gCursorHideLevel - 1; below 0 it is clamped to 0 (an unbalanced
   ShowCursor is harmless); at 0 it redraws - D1/D2 = gMousePos into SaveUnderCursor (pushed and
   popped, since it subtracts the hotspot) and DrawMouseCursor. The new level is stored only after
   the redraw, so the VBL mouse handler (which moves the cursor only at level 0) never draws over a
   half-drawn cursor.
   ---- C version (ikbd.c, C_CODE):
   one level of hiding less (never below 0); at 0 the cursor is
   drawn at gMousePos. The level is stored only after the drawing, so the
   VBL handler never draws over a half-drawn cursor. */

void ShowCursor(void)

{
  int iVar1;
  short x;
  short y;
  
  y = gMousePos.v;
  x = gMousePos.h;
                    /* D0 = gCursorHideLevel - 1 (kept in the register until the end) */
  iVar1 = gCursorHideLevel + -1;
                    /* below 0: unbalanced ShowCursor - clamp the level to 0 */
  if (-1 < iVar1) {
    if (iVar1 != 0) {
      gCursorHideLevel = iVar1;
      return;
    }
                    /* level 0: D1/D2 = gMousePos, saved across SaveUnderCursor (which subtracts the
                       hotspot from them) */
    SaveUnderCursor(gMousePos.h,gMousePos.v);
                    /* DrawMouseCursor(D1 = gMousePos.h, D2 = gMousePos.v) */
    DrawMouseCursor(x,y);
  }
                    /* store the level only now: the VBL handler moves the cursor only at level 0,
                       never during the redraw */
  gCursorHideLevel = 0;
  return;
}


// ===== GetCursorLevel @ 0002f9a2

/* -gCursorHideLevel: 0 shown, < 0 hidden.
   Named: returns -(hide level)
   ---- C version (ikbd.c, C_CODE):
   -(the hide level): 0 shown, < 0 hidden. */

short GetCursorLevel(void)

{
  return -gCursorHideLevel;
}


// ===== SetCursor @ 0002f9ac

/* Sets gCursor (redrawing it if visible); sets gCursorAnimate for the animated hourglasses.
   ---- C version (ikbd.c, C_CODE):
   selects the cursor c, redrawn at once if it is shown; the two
   hourglasses (gCursors[2] and [4]) start the VBL's animation. */

void SetCursor(Cursor *c)

{
  short x;
  short y;
  
  if (gCursorHideLevel == 0) {
    gCursorHideLevel = 1;
    RestoreUnderCursor();
    y = gMousePos.v;
    x = gMousePos.h;
    gCursor = c;
    SaveUnderCursor(gMousePos.h,gMousePos.v);
    DrawMouseCursor(x,y);
    gCursorHideLevel = 0;
  }
  else {
    gCursor = c;
  }
  gCursorAnimate._0_1_ = -(gCursor == gCursors + 4 || gCursor == gCursors + 2);
  return;
}


// ===== InitCursor @ 0002fa22

/* Selects the standard cutlass cursor gCursors[0] and redraws it.
   ---- C version (ikbd.c, C_CODE):
   selects the cutlass gCursors[0], stops the animation and shows
   the cursor: a hidden cursor is drawn and its level set to 0 (whatever it
   was), a shown one redrawn unless it already is the cutlass. */

void InitCursor(void)

{
  short x;
  short y;
  
  gCursorAnimate = 0;
  if (gCursorHideLevel == 0) {
    if (gCursor == gCursors) {
      gCursorAnimate = 0;
      return;
    }
    gCursorHideLevel = 1;
    RestoreUnderCursor();
  }
  y = gMousePos.v;
  x = gMousePos.h;
  gCursor = gCursors;
  SaveUnderCursor(gMousePos.h,gMousePos.v);
  DrawMouseCursor(x,y);
  gCursorHideLevel = 0;
  return;
}


// ===== SetMousePosition @ 0002fa7c

/* Queues *pt as the new mouse position (gMouseSetPos, gMouseSetPending); VblMouseHandler applies
   it.
   Named: requests a new mouse position (applied by the VBL handler)
   ---- C version (ikbd.c, C_CODE):
   queues *pt as the new mouse position; the VBL handler takes it
   (without clamping). */

void SetMousePosition(Point *pt)

{
  gMouseSetPos = *pt;
  gMouseSetPending._0_1_ = 0xff;
  return;
}


// ===== ShieldCursor @ 0002fa8e

/* Registers (no frame, saves nothing; clobbers D0-D2, and A0-A2 when it hides the cursor): in A0 =
   Rect * in screen coordinates. Does nothing if the cursor is already hidden. D2 = 16 margin; D0/D1
   = the cursor's area, x (gCursorTopLeft.h & ~15) - 16 .. + 48 and y gCursorTopLeft.v - 16 .. + 36
   (the 32 x 20 saved area plus about 16 pixels all round), each clipped to r; if they overlap
   (touching counts) HideCursor and gCursorShielded = 0xFF. Pair with UnshieldCursor. Callers
   (DrawLineLow, SetPixel, FillRectLow, CopyBitsLow) reload D0-D2/A0 afterwards.
   ---- C version (ikbd.c, C_CODE):
   hides the cursor if the screen rectangle *r comes near it: the
   cursor's chunks (32 x 20 pixels from gCursorTopLeft, x rounded down to a
   chunk) and 16 pixels around them, edges touching counting. Nothing if the
   cursor is hidden already. Pair it with UnshieldCursor. (The assembly takes
   r in A0.) */

void ShieldCursor(Rect *r)

{
  int iVar1;
  int iVar2;
  
                    /* cursor already hidden: nothing to do */
  if (gCursorHideLevel == 0) {
                    /* D0/D1 = cursor chunk x (gCursorTopLeft.h & ~15) .. + 32, widened by D2 = 16
                       to -16 .. +48 */
    iVar1 = (gCursorTopLeft.h & 0xfff0U) - 0x10;
    iVar2 = (gCursorTopLeft.h & 0xfff0U) + 0x30;
                    /* clip to r->left / r->right; D1 < D0 -> no horizontal overlap */
    if (iVar1 < r->left) {
      iVar1 = r->left;
    }
    if (r->right < iVar2) {
      iVar2 = r->right;
    }
    if (iVar1 <= iVar2) {
                    /* D0/D1 = gCursorTopLeft.v .. + 20, widened by 16 to -16 .. +36; clip to r->top
                       / r->bottom */
      iVar1 = gCursorTopLeft.v + -0x10;
      iVar2 = gCursorTopLeft.v + 0x24;
      if (iVar1 < r->top) {
        iVar1 = r->top;
      }
      if (r->bottom < iVar2) {
        iVar2 = r->bottom;
      }
      if (iVar1 <= iVar2) {
                    /* overlap: HideCursor (clobbers A0-A2) and gCursorShielded = 0xFF */
        HideCursor();
        gCursorShielded.shielded = 0xff;
      }
    }
  }
  return;
}


// ===== UnshieldCursor @ 0002fafa

/* Registers (no inputs, no frame, saves nothing): if gCursorShielded is 0 only the condition codes
   change. Otherwise clears it and BRA ShowCursor (tail call - ShowCursor returns to our caller),
   which changes D0 and, when the hide level reaches 0, redraws the cursor and clobbers D0-D2/A0-A2.
   Reached by JSR at the end of DrawLineLow, FillRectLow and CopyBitsLow, and as the return address
   pushed by SetPixel.
   ---- C version (ikbd.c, C_CODE):
   shows the cursor again if ShieldCursor hid it. */

void UnshieldCursor(void)

{
                    /* not shielded: return with only the condition codes changed */
  if (gCursorShielded.shielded == 0) {
    return;
  }
                    /* clear the flag and tail-call ShowCursor: its RTS returns to our caller */
  gCursorShielded.shielded = 0;
  ShowCursor();
  return;
}


// ===== DissolveCopy @ 0002fb0e

/* Named: copies a rect between bitmaps pixel by pixel in LFSR pseudo-random order (dissolve fade)
   ---- C version (blit.c, C_CODE):
   copies the pixels of area (left, top, right, bottom inclusive,
   in the 160-byte-line bitmaps src and dst) from src to dst one at a time,
   in the pseudo-random order of a 17-bit LFSR (taps 0x12000): state bits
   0-7 are y - top, bits 8-16 are x - left.  Every state but 0 comes up once
   (state 1 twice: the sequence is run to its end once more), then (left,
   top) is copied, the one pixel that state 0 would be; that last pixel is
   copied even when area is empty. */

void DissolveCopy(Ptr src,Ptr dst,Rect *area)

{
  uint uVar1;
  uint uVar2;
  ulong uVar3;
  ulong lfsr;
  uint *srcWord;
  uint *dstWord;
  long pass;
  int bottom;
  int left;
  int offset;
  int right;
  int top;
  
  top = area->top;
  pass = 0;
  left = area->left;
  right = area->right;
  bottom = area->bottom;
  lfsr = 1;
LAB_0002fb46:
  do {
    uVar1 = (uint)lfsr & 0xff;
    if ((bottom + 1) - top <= (int)uVar1) goto LAB_0002fbb0;
    uVar3 = lfsr >> 8;
    if ((right + 1) - left <= (int)(lfsr >> 8)) goto LAB_0002fbb0;
    while( true ) {
      uVar2 = left + (int)uVar3;
      offset = ((int)(uVar2 & 0xfff0) >> 1) +
               *(int *)((long)gScreenRowOffset + (long)(int)((top + uVar1) * 2));
      srcWord = (uint *)(src + offset);
      dstWord = (uint *)(dst + offset);
      uVar2 = 0x8000 >> (uVar2 & 0xf);
      *dstWord = *dstWord ^ uVar2 & (*dstWord ^ *srcWord);
      uVar1 = dstWord[1];
      dstWord[1] = uVar1 ^ uVar2 & (uVar1 ^ srcWord[1]);
      uVar1 = dstWord[2];
      dstWord[2] = uVar1 ^ uVar2 & (uVar1 ^ srcWord[2]);
      uVar1 = dstWord[3];
      dstWord[3] = uVar1 ^ uVar2 & (uVar1 ^ srcWord[3]);
LAB_0002fbb0:
      uVar3 = lfsr & 1;
      lfsr = lfsr >> 1;
      if (uVar3 == 0) goto LAB_0002fb46;
      if (lfsr != 0) {
        lfsr = lfsr ^ 0x12000;
        goto LAB_0002fb46;
      }
      if (pass == 0) break;
      if (1 < pass) {
        return;
      }
      uVar1 = 0;
      uVar3 = 0;
      pass = pass + 1;
      lfsr = 1;
    }
    lfsr = 0x12000;
    pass = 1;
  } while( true );
}


// ===== DrawMaskedBitmap @ 0002fbdc

/* Named: clipped 4-plane blit with a 1-plane mask (optional XOR mode), used for MSpr sprites
   ---- C version (blit.c, C_CODE):
   draws a 4-plane image (planes: rows of ((width + 15) & ~15) / 16
   chunks of 4 plane words) through its 1-plane mask (mask: one word per
   chunk; 1 = draw the image pixel) at (x, y) into the 160-byte-line bitmap
   screen, clipped to clip (left, top inclusive; right, bottom exclusive).
   xorMode != 0 draws the image inverted where the mask is set.
   
   As in the assembly: whole 16-pixel chunks are clipped by stepping the
   source; the pixels left of the clip are masked only in the first screen
   chunk and those right of it only in the last; a row of the image that
   does not start on a chunk boundary covers one screen chunk more than it
   has source chunks, and the last one holds only what spills over from the
   one before (so the last source chunk of an image whose width is not a
   multiple of 16 can be dropped).  It reads the plane words of the chunk
   before each row (masked out). */

void DrawMaskedBitmap(void *screen,short x,short y,ushort *planes,short width,short height,
                     ushort *mask,Rect *clip,short xorMode)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  int iVar7;
  ulong uVar6;
  uint uVar8;
  int iVar9;
  int iVar10;
  uint *puVar11;
  ushort *puVar12;
  uint *puVar13;
  uint *puVar14;
  ushort *puVar15;
  ushort leftMask;
  ushort rightMask;
  
  iVar10 = height + -1;
  if (y < clip->top) {
    iVar5 = y - clip->top;
    iVar10 = iVar10 + iVar5;
    if (iVar10 < 0) {
      return;
    }
    iVar5 = (width + 0xfU & 0xfff0) * -iVar5;
    planes = (ushort *)((long)(iVar5 >> 1) + (long)planes);
    mask = (ushort *)((long)(iVar5 >> 3) + (long)mask);
    y = clip->top;
  }
  if (((height + y) - clip->bottom < 0) ||
     (iVar10 = iVar10 - ((height + y) - clip->bottom), -1 < iVar10)) {
    leftMask = 0xffff;
    rightMask = 0xffff;
    iVar5 = width;
    if (x < clip->left) {
      iVar7 = -(x - clip->left);
      if (width <= iVar7) {
        return;
      }
      for (; -1 < iVar7 + -0x10; iVar7 = iVar7 + -0x10) {
        x = x + 16;
        planes = planes + 4;
        mask = mask + 1;
        iVar5 = iVar5 + -0x10;
      }
      leftMask = *(ushort *)((long)gLeftEdgeMask + (long)(iVar7 * 2));
    }
    if (x < clip->right) {
      if (clip->right < iVar5 + x) {
        for (iVar7 = (iVar5 + x) - clip->right; -1 < iVar7 + -0x10; iVar7 = iVar7 + -0x10) {
          iVar5 = iVar5 + -0x10;
        }
        rightMask = *(ushort *)((long)gRightEdgeMask + (long)((iVar7 + -0xf) * -2));
      }
      puVar11 = (uint *)((long)screen +
                        (long)((int)(x & 0xfff0U) >> 1) +
                        (long)*(int *)((long)gScreenRowOffset + (long)(y * 2)));
      uVar4 = width + 0xfU & 0xfff0;
      uVar3 = uVar4 >> 1;
      uVar4 = uVar4 >> 3;
      iVar5 = (x + iVar5 + -1 >> 4) - (x >> 4);
      iVar7 = (0x13 - iVar5) * 8;
      uVar2 = x & 0xf;
      if (-1 < (int)(uVar2 - 8)) {
        uVar2 = -(uVar2 - 0x10);
        puVar15 = planes + -4;
LAB_0002fd18:
        uVar6 = (ulong)(*mask & leftMask);
        puVar12 = puVar15;
        puVar13 = mask;
        iVar9 = iVar5;
        if (iVar5 == 0) {
          uVar6 = (ulong)(rightMask & *mask & leftMask);
        }
        do {
          uVar6 = (uVar6 << (uVar2 & 0x3f)) >> 0x10;
          puVar14 = puVar13;
          while( true ) {
            uVar8 = (uint)uVar6;
            if (uVar8 != 0) {
              if (xorMode == 0) {
                *puVar11 = *puVar11 ^
                           uVar8 & (*puVar11 ^
                                   (uint)((ulong)(CONCAT22(*puVar12,puVar12[4]) << (uVar2 & 0x3f))
                                         >> 0x10));
                uVar1 = puVar11[1];
                puVar11[1] = uVar1 ^ uVar8 & (uVar1 ^ (uint)((ulong)(CONCAT22(puVar12[1],puVar12[5])
                                                                    << (uVar2 & 0x3f)) >> 0x10));
                uVar1 = puVar11[2];
                puVar11[2] = uVar1 ^ uVar8 & (uVar1 ^ (uint)((ulong)(CONCAT22(puVar12[2],puVar12[6])
                                                                    << (uVar2 & 0x3f)) >> 0x10));
                uVar1 = puVar11[3];
                puVar11[3] = uVar1 ^ uVar8 & (uVar1 ^ (uint)((ulong)(CONCAT22(puVar12[3],puVar12[7])
                                                                    << (uVar2 & 0x3f)) >> 0x10));
              }
              else {
                *puVar11 = *puVar11 ^
                           uVar8 & (uVar8 ^ *puVar11 ^
                                            (uint)((ulong)(CONCAT22(*puVar12,puVar12[4]) <<
                                                          (uVar2 & 0x3f)) >> 0x10));
                uVar1 = puVar11[1];
                puVar11[1] = uVar1 ^ uVar8 & (uVar8 ^ uVar1 ^ (uint)((ulong)(CONCAT22(puVar12[1],
                                                                                      puVar12[5]) <<
                                                                            (uVar2 & 0x3f)) >> 0x10)
                                             );
                uVar1 = puVar11[2];
                puVar11[2] = uVar1 ^ uVar8 & (uVar8 ^ uVar1 ^ (uint)((ulong)(CONCAT22(puVar12[2],
                                                                                      puVar12[6]) <<
                                                                            (uVar2 & 0x3f)) >> 0x10)
                                             );
                uVar1 = puVar11[3];
                puVar11[3] = uVar1 ^ uVar8 & (uVar8 ^ uVar1 ^ (uint)((ulong)(CONCAT22(puVar12[3],
                                                                                      puVar12[7]) <<
                                                                            (uVar2 & 0x3f)) >> 0x10)
                                             );
              }
            }
            puVar12 = puVar12 + 4;
            puVar11 = puVar11 + 4;
            iVar9 = iVar9 + -1;
            if (iVar9 == -1) {
              puVar11 = (uint *)((long)iVar7 + (long)puVar11);
              puVar15 = (ushort *)((long)(int)uVar3 + (long)puVar15);
              mask = (ushort *)((long)(int)uVar4 + (long)mask);
              iVar10 = iVar10 + -1;
              if (iVar10 == -1) {
                return;
              }
              goto LAB_0002fd18;
            }
            puVar13 = puVar14 + 1;
            if (iVar9 != 0) break;
            uVar6 = (ulong)((rightMask & *puVar14) << (uVar2 & 0x3f));
            puVar14 = puVar13;
          }
          uVar6 = CONCAT22(*puVar14,*puVar13);
        } while( true );
      }
      do {
        uVar6 = (ulong)(leftMask & *mask);
        puVar15 = planes;
        puVar13 = mask + 1;
        iVar9 = iVar5;
        if (iVar5 == 0) {
          uVar6 = (ulong)(rightMask & leftMask & *mask);
        }
        while( true ) {
          uVar8 = (uint)(uVar6 >> uVar2);
          if (uVar8 != 0) {
            if (xorMode == 0) {
              *puVar11 = *puVar11 ^
                         uVar8 & (*puVar11 ^ (uint)(CONCAT22(puVar15[-4],*puVar15) >> uVar2));
              uVar1 = puVar11[1];
              puVar11[1] = uVar1 ^ uVar8 & (uVar1 ^ (uint)(CONCAT22(puVar15[-3],puVar15[1]) >> uVar2
                                                          ));
              uVar1 = puVar11[2];
              puVar11[2] = uVar1 ^ uVar8 & (uVar1 ^ (uint)(CONCAT22(puVar15[-2],puVar15[2]) >> uVar2
                                                          ));
              uVar1 = puVar11[3];
              puVar11[3] = uVar1 ^ uVar8 & (uVar1 ^ (uint)(CONCAT22(puVar15[-1],puVar15[3]) >> uVar2
                                                          ));
            }
            else {
              *puVar11 = *puVar11 ^
                         uVar8 & (uVar8 ^ *puVar11 ^ (uint)(CONCAT22(puVar15[-4],*puVar15) >> uVar2)
                                 );
              uVar1 = puVar11[1];
              puVar11[1] = uVar1 ^ uVar8 & (uVar8 ^ uVar1 ^ (uint)(CONCAT22(puVar15[-3],puVar15[1])
                                                                  >> uVar2));
              uVar1 = puVar11[2];
              puVar11[2] = uVar1 ^ uVar8 & (uVar8 ^ uVar1 ^ (uint)(CONCAT22(puVar15[-2],puVar15[2])
                                                                  >> uVar2));
              uVar1 = puVar11[3];
              puVar11[3] = uVar1 ^ uVar8 & (uVar8 ^ uVar1 ^ (uint)(CONCAT22(puVar15[-1],puVar15[3])
                                                                  >> uVar2));
            }
          }
          puVar15 = puVar15 + 4;
          puVar11 = puVar11 + 4;
          iVar9 = iVar9 + -1;
          if (iVar9 == -1) break;
          uVar1 = puVar13[-1];
          puVar14 = puVar13 + 1;
          uVar8 = *puVar13;
          uVar6 = CONCAT22(uVar1,uVar8);
          puVar13 = puVar14;
          if ((iVar9 == 0) && (uVar6 = CONCAT22(uVar1,rightMask & uVar8), uVar2 != 0)) {
            uVar6 = (ulong)(rightMask & uVar1) << 0x10;
          }
        }
        puVar11 = (uint *)((long)iVar7 + (long)puVar11);
        planes = (ushort *)((long)(int)uVar3 + (long)planes);
        mask = (ushort *)((long)(int)uVar4 + (long)mask);
        iVar10 = iVar10 + -1;
      } while (iVar10 != -1);
    }
  }
  return;
}


// ===== ReplaceColorInRect @ 0002ff3c

/* Pixels of colour from become colour to in (left, top) .. (right, bottom) of port's bitmap.
   ---- C version (blit.c, C_CODE):
   in port's bitmap (160-byte lines), the pixels of colour from in
   the rectangle (left, top) .. (right, bottom), all inclusive, become colour
   to.  The rectangle must not be empty (the counts are dbf counts). */

void ReplaceColorInRect(GrafPort *port,short left,short top,short right,short bottom,short from,
                       short to)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  long lVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  int iVar10;
  int iVar11;
  uint *puVar12;
  uint *puVar13;
  
  iVar11 = bottom - top;
  puVar12 = (uint *)((port->portBits).baseAddr +
                    (long)((int)(left & 0xfff0U) >> 1) +
                    (long)*(int *)((long)gScreenRowOffset + (long)(top * 2)));
  uVar1 = *(uint *)((long)gLeftEdgeMask + (long)(int)((left & 0xfU) * 2));
  uVar2 = *(uint *)((long)gRightEdgeMask + (long)(int)((right & 0xfU) * 2));
  iVar3 = ((uint)right >> 4) - ((uint)left >> 4);
  lVar4 = (long)(to << 3);
  do {
    uVar5 = uVar1;
    iVar10 = iVar3;
    do {
      if (iVar10 == 0) {
        uVar5 = uVar2 & uVar5;
      }
      uVar6 = *puVar12;
      if ((from & 1U) == 0) {
        uVar6 = ~uVar6;
      }
      uVar7 = puVar12[1];
      if ((from & 2U) == 0) {
        uVar7 = ~uVar7;
      }
      uVar8 = puVar12[2];
      if ((from & 4U) == 0) {
        uVar8 = ~uVar8;
      }
      puVar13 = puVar12 + 4;
      uVar9 = puVar12[3];
      if ((from & 8U) == 0) {
        uVar9 = ~uVar9;
      }
      uVar9 = uVar9 & uVar8 & uVar7 & uVar6 & uVar5;
      *puVar12 = *puVar12 ^ uVar9 & (*puVar12 ^ *(uint *)((long)gColourPlanes[0] + lVar4));
      uVar5 = puVar12[1];
      puVar12[1] = uVar5 ^ uVar9 & (uVar5 ^ *(uint *)((long)gColourPlanes[0] + lVar4 + 2));
      uVar5 = puVar12[2];
      puVar12[2] = uVar5 ^ uVar9 & (uVar5 ^ *(uint *)((long)gColourPlanes[0] + lVar4 + 4));
      uVar5 = puVar12[3];
      puVar12[3] = uVar5 ^ uVar9 & (uVar5 ^ *(uint *)((long)gColourPlanes[0] + lVar4 + 6));
      uVar5 = 0xffff;
      iVar10 = iVar10 + -1;
      puVar12 = puVar13;
    } while (iVar10 != -1);
    puVar12 = (uint *)((long)((0x13 - iVar3) * 8) + (long)puVar13);
    iVar11 = iVar11 + -1;
  } while (iVar11 != -1);
  return;
}


// ===== CopyScreen @ 0003004e

/* Copies a 32000-byte screen.
   ---- C version (blit.c, C_CODE):
   copies a 32000-byte screen from src to dst. */

void CopyScreen(void *src,void *dst)

{
  int iVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  
  iVar1 = 999;
  do {
    *(undefined4 *)dst = *(undefined4 *)src;
    *(undefined4 *)((long)dst + 4) = *(undefined4 *)((long)src + 4);
    *(undefined4 *)((long)dst + 8) = *(undefined4 *)((long)src + 8);
    *(undefined4 *)((long)dst + 0xc) = *(undefined4 *)((long)src + 0xc);
    *(undefined4 *)((long)dst + 0x10) = *(undefined4 *)((long)src + 0x10);
    *(undefined4 *)((long)dst + 0x14) = *(undefined4 *)((long)src + 0x14);
    puVar2 = (undefined4 *)((long)src + 0x1c);
    puVar3 = (undefined4 *)((long)dst + 0x1c);
    *(undefined4 *)((long)dst + 0x18) = *(undefined4 *)((long)src + 0x18);
    src = (void *)((long)src + 0x20);
    dst = (void *)((long)dst + 0x20);
    *puVar3 = *puVar2;
    iVar1 = iVar1 + -1;
  } while (iVar1 != -1);
  return;
}


// ===== FillScreenColor @ 00030070

/* Fills a 32000-byte screen with colour (two planes longs from gColourPlanes[colour]).
   ---- C version (blit.c, C_CODE):
   fills a 32000-byte screen with colour: the two longs of
   gColourPlanes[colour] (planes 0-1 and 2-3) alternately. */

void FillScreenColor(void *screen,short colour)

{
  undefined4 uVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 *puVar4;
  
  uVar2 = *(undefined4 *)((long)gColourPlanes[0] + (long)(colour << 3));
  uVar1 = *(undefined4 *)((long)gColourPlanes[0] + (long)(colour << 3) + 4);
  iVar3 = 999;
  do {
    *(undefined4 *)screen = uVar2;
    *(undefined4 *)((long)screen + 4) = uVar1;
    *(undefined4 *)((long)screen + 8) = uVar2;
    *(undefined4 *)((long)screen + 0xc) = uVar1;
    *(undefined4 *)((long)screen + 0x10) = uVar2;
    *(undefined4 *)((long)screen + 0x14) = uVar1;
    puVar4 = (undefined4 *)((long)screen + 0x1c);
    *(undefined4 *)((long)screen + 0x18) = uVar2;
    screen = (void *)((long)screen + 0x20);
    *puVar4 = uVar1;
    iVar3 = iVar3 + -1;
  } while (iVar3 != -1);
  return;
}


// ===== LZW_Decompress @ 000303a0

/* MPS Labs LZW (analysis/tools/mpslzw.py is a direct port). Big-endian 16-bit words, codes taken
   least-significant bit first; the low byte of the first word (src[1]) is the maximum code width
   (11 in Pirates!) and its high byte (src[0]) already holds the first 8 code bits. Codes start at 9
   bits and widen when nextCode reaches the limit; no clear code - past the maximum width the
   dictionary (gLzwPrefix / gLzwSuffix, 2048 entries) is reset to the 256 literals. An odd final
   byte is read as 8 more bits. KwKwK (code == nextCode) handled; the first code after a start also
   adds an entry with the previous code as prefix (prevCode is not initialised; after a restart it
   is the previous round's last code). Output is not bounded, and the maximum code width is not
   checked against the 2048-entry tables (over 11, prefix runs into suffix and suffix past 0x39B5A).
   Returns 0 when the input runs out, -1 on a code above nextCode. Callers: LoadAnimPicture ('Anim'
   resources) and ShowTitlePicture.
   ---- C version (lzw.c, C_CODE):
   LZW_Decompress (bug 2.7): LZW_DecodeMax with LZW_OUT_MAX bytes of output
   at most. LoadAnimPicture's picture buffer is smaller (32,000 bytes); a
   caller that knows its buffer should call LZW_DecodeMax. */

short LZW_Decompress(uchar *src,uchar *dst,long srcLen)

{
  uint uVar1;
  uchar unaff_D2b;
  uint code;
  uint uVar2;
  int nbits;
  uint nextCode;
  char maxBits;
  uint word;
  uint avail;
  uint *in;
  ushort *prefix;
  uchar *suffix;
  uchar *puVar3;
  uchar *puVar4;
  uchar *stackTop;
  uchar stack [6];
  int limit;
  uint mask;
  uint prevCode;
  char oddByte;
  
  oddByte = -((srcLen & 1U) != 0);
  prefix = gLzwPrefix;
  suffix = gLzwSuffix;
  in = (uint *)(src + 2);
  word = *(uint *)src;
  maxBits = (char)word;
  avail = 8;
  stackTop = stack + 6;
  do {
                    /* [C_CODE lzw.c] (re)start: the 256 literals, the rest empty (ResetDict
                       0x30496) */
    prefix = prefix + 0x800;
    suffix = suffix + 0x800;
    nbits = 0x6ff;
    do {
      prefix = prefix + -1;
      *prefix = 0xffff;
      suffix = suffix + -1;
      *suffix = '\0';
      nbits = nbits + -1;
    } while (nbits != -1);
    nbits = 0xff;
    do {
      prefix = prefix + -1;
      *prefix = 0xffff;
      suffix = suffix + -1;
      *suffix = (uchar)nbits;
      nbits = nbits + -1;
    } while (nbits != -1);
    nbits = 9;
    nextCode = 0x100;
    mask = 0x1ff;
    limit = 0x200;
    do {
      do {
                    /* [C_CODE lzw.c] the next code (ReadCode 0x303DA): leftover bits, then whole
                       words */
        code = word >> (0x10 - avail & 0x3f);
        while ((int)avail < nbits) {
          if (in < src + (srcLen & 0xfffffffe)) {
            word = *in;
            code = word << (avail & 0x3f) | code;
            avail = avail + 0x10;
            in = in + 1;
          }
          else {
            if (oddByte == '\0') {
              return 0;
            }
            oddByte = '\0';
            word = (uint)*(byte *)in;
            code = (uint)*(byte *)in << (avail & 0x3f) | code;
            avail = avail + 8;
            in = (uint *)((long)in + 1);
          }
        }
        avail = avail - nbits;
        code = mask & code;
        if ((int)nextCode < (int)code) {
          return -1;
        }
        uVar2 = code;
        if (code == nextCode) {
          puVar3 = stackTop + -2;
          stackTop = stackTop + -2;
          *puVar3 = unaff_D2b;
          uVar2 = prevCode;
        }
                    /* [C_CODE lzw.c] its string, last byte first (DecodeCode 0x30410) */
        while (uVar1 = *(uint *)((long)prefix + (long)(int)(uVar2 * 2)), uVar1 != 0xffff) {
          puVar4 = stackTop + -2;
          stackTop = stackTop + -2;
          *puVar4 = suffix[(int)uVar2];
          uVar2 = uVar1;
        }
        unaff_D2b = suffix[(int)uVar2];
        *dst = unaff_D2b;
        for (; dst = dst + 1, stack + 6 != stackTop; stackTop = stackTop + 2) {
          *dst = *stackTop;
        }
                    /* [C_CODE lzw.c] a new entry: the previous string + this one's first byte
                       (AddEntry 0x30434) */
        *(uint *)((long)prefix + (long)(int)(nextCode * 2)) = prevCode;
        suffix[(int)nextCode] = unaff_D2b;
        nextCode = nextCode + 1;
        prevCode = code;
      } while ((int)nextCode < limit);
      nbits = nbits + 1;
      limit = limit * 2;
      mask = limit - 1;
    } while ((char)nbits <= maxBits);
  } while( true );
}


// ===== pow @ 000304d4

/* Mark Williams C libm 2.1.7: pow.o */

double pow(double x,double y)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  double dVar4;
  byte *right;
  double *pdVar5;
  double r;
  bool negate;
  
  negate = false;
  iVar1 = ilcmp(x,(double *)kPowZero);
  if (iVar1 == 0) {
    iVar1 = ilcmp(y,(double *)kPowZero);
    if (iVar1 < 1) {
LAB_00030518:
      errno = 0x1f;
    }
    r._0_4_ = 0;
    r._4_4_ = 0;
    goto LAB_0003070a;
  }
  r = modf(y,&r);
  iVar1 = ilcmp(x,(double *)kPowZero);
  if (iVar1 < 0) {
    iVar1 = ilcmp(r,(double *)kPowZero);
    if (iVar1 != 0) goto LAB_00030518;
    x._0_4_ = x._0_4_ ^ 0x80000000;
    uVar2 = idcvt(y);
    x = (double)CONCAT44(x._0_4_,x._4_4_);
    if ((uVar2 & 1) != 0) {
      negate = true;
      x = (double)CONCAT44(x._0_4_,x._4_4_);
    }
  }
  iVar1 = ilcmp(y,(double *)kPowZero);
  if (iVar1 < 0) {
    y = -y;
  }
  iVar3 = ilcmp(r,(double *)kPowZero);
  if (iVar3 == 0) {
    iVar3 = ilcmp(y,(double *)kPow16384);
    if (0 < iVar3) goto LAB_00030620;
    r = 512.0;
    uVar2 = udcvt(y);
    for (; uVar2 != 0; uVar2 = uVar2 >> 1) {
      if ((uVar2 & 1) != 0) {
        ddlmul(&r,&x);
      }
      ddlmul(&x,&x);
    }
  }
  else {
LAB_00030620:
    right = kPowLog2of10;
    pdVar5 = &y;
    dVar4 = log10(x);
    dVar4 = dlmul(dVar4,pdVar5);
    dVar4 = dlmul(dVar4,(double *)right);
    r = _two(dVar4);
  }
  if (iVar1 < 0) {
    pdVar5 = &r;
    dVar4 = dicvt(1);
    r = dldiv(dVar4,pdVar5);
  }
  if (negate) {
    r = -r;
  }
LAB_0003070a:
  return (double)CONCAT44(r._0_4_,r._4_4_);
}


// ===== sqrt @ 0003072a

/* Mark Williams C libm 2.1.7: sqrt.o */

double sqrt(double x)

{
  int iVar1;
  double dVar2;
  double *right;
  undefined2 uVar3;
  undefined2 uVar4;
  short exp;
  double r;
  
  iVar1 = ilcmp(x,(double *)kSqrtZero);
  if (iVar1 < 0) {
    errno = 0x1f;
  }
  else {
    iVar1 = ilcmp(x,(double *)kSqrtZero);
    if (iVar1 != 0) {
      iVar1 = 6;
      r = frexp(x,&exp);
      r = ldexp(512.0,exp / 2);
      do {
        uVar3 = 3;
        uVar4 = 0x828;
        right = &r;
        dVar2 = dldiv(x,&r);
        dVar2 = dladd(dVar2,right);
        dVar2 = dldiv(dVar2,(double *)CONCAT22(uVar3,uVar4));
        iVar1 = iVar1 + -1;
        r = dVar2;
      } while (iVar1 != 0);
      r._0_4_ = (undefined4)((ulonglong)dVar2 >> 0x20);
      r._4_4_ = SUB84(dVar2,0);
      goto LAB_0003081a;
    }
  }
  r._0_4_ = 0;
  r._4_4_ = 0;
LAB_0003081a:
  return (double)CONCAT44(r._0_4_,r._4_4_);
}


// ===== _two @ 00030830

/* Mark Williams C libm 2.1.7: two.o */

double _two(double x)

{
  int iVar1;
  double dVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  double *right;
  undefined2 uVar6;
  double ipart;
  double r;
  double q;
  double xp;
  
  iVar1 = ilcmp(x,(double *)kTwo127);
  if (iVar1 < 1) {
    x = modf(x,&ipart);
    iVar1 = ilcmp(x,(double *)kTwoHalf);
    if (0 < iVar1) {
      ddlsub(&x,(double *)kTwoHalf);
    }
    r = dlmul(x,&x);
    right = &x;
    dVar2 = _pol(r,(double *)gTwoPolyP,3);
    xp = dlmul(dVar2,right);
    q = _pol(r,(double *)gTwoPolyQ,3);
    dVar2 = dlsub(q,&xp);
    uVar3 = (undefined2)((ulonglong)dVar2 >> 0x30);
    uVar4 = (undefined2)((ulonglong)dVar2 >> 0x20);
    uVar5 = (undefined2)((ulonglong)dVar2 >> 0x10);
    uVar6 = SUB82(dVar2,0);
    dVar2 = dladd(q,&xp);
    r = drdiv(dVar2,(double)CONCAT62(CONCAT42(CONCAT22(uVar3,uVar4),uVar5),uVar6));
    if (0 < iVar1) {
      ddlmul(&r,(double *)kTwoSqrt2);
    }
    iVar1 = idcvt((double)CONCAT62(CONCAT42(ipart._0_4_,(int)((ulong)ipart._4_4_ >> 0x10)),
                                   (int)ipart._4_4_));
    dVar2 = ldexp(r,iVar1);
    r._0_4_ = (undefined4)((ulonglong)dVar2 >> 0x20);
    r._4_4_ = SUB84(dVar2,0);
  }
  else {
    errno = 0x1e;
    r._0_4_ = 0x7df0bdc2;
    r._4_4_ = 0x1abb48db;
  }
  return (double)CONCAT44(r._0_4_,r._4_4_);
}


// ===== log10 @ 000309e0

/* Mark Williams C libm 2.1.7: log10.o */

double log10(double x)

{
  int iVar1;
  double dVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined4 uVar7;
  double *right;
  byte *right_00;
  short exp;
  double z;
  double r;
  
  iVar1 = ilcmp(x,(double *)kLog10Zero);
  if (iVar1 < 1) {
    errno = 0x1f;
  }
  else {
    iVar1 = ilcmp(x,(double *)kLog10One);
    if (iVar1 != 0) {
      x = frexp(x,&exp);
      ddlmul(&x,(double *)kLog10Sqrt2);
      dVar2 = dladd(x,(double *)kLog10One);
      uVar3 = (undefined2)((ulonglong)dVar2 >> 0x30);
      uVar4 = (undefined2)((ulonglong)dVar2 >> 0x20);
      uVar7 = SUB84(dVar2,0);
      dVar2 = dlsub(x,(double *)kLog10One);
      z = drdiv(dVar2,(double)CONCAT44(CONCAT22(uVar3,uVar4),uVar7));
      r = dlmul(z,&z);
      right = &z;
      dVar2 = _pol(r,(double *)gLog10PolyQ,4);
      uVar3 = (undefined2)((ulonglong)dVar2 >> 0x30);
      uVar4 = (undefined2)((ulonglong)dVar2 >> 0x20);
      uVar5 = (undefined2)((ulonglong)dVar2 >> 0x10);
      uVar6 = SUB82(dVar2,0);
      dVar2 = _pol(r,(double *)gLog10PolyP,4);
      dVar2 = drdiv(dVar2,(double)CONCAT62(CONCAT42(CONCAT22(uVar3,uVar4),uVar5),uVar6));
      r = dlmul(dVar2,right);
      right_00 = kLog10Log10of2;
      uVar3 = 3;
      uVar4 = 0xb9a;
      dVar2 = dicvt(exp);
      dVar2 = dlsub(dVar2,(double *)CONCAT22(uVar3,uVar4));
      dVar2 = dlmul(dVar2,(double *)right_00);
      ddradd(&r,dVar2);
      goto LAB_00030b7e;
    }
  }
  r._0_4_ = 0;
  r._4_4_ = 0;
LAB_00030b7e:
  return (double)CONCAT44(r._0_4_,r._4_4_);
}


// ===== _pol @ 00030baa

/* Mark Williams C libm 2.1.7: pol.o */

double _pol(double x,double *c,int n)

{
  int iVar1;
  int i;
  double dVar2;
  double xn;
  double sum;
  
  sum._0_4_ = *(undefined4 *)c;
  sum._4_4_ = *(undefined4 *)((long)c + 4);
  iVar1 = n + -1;
  xn = x;
  for (i = 1; i < iVar1; i = i + 1) {
    dVar2 = dlmul(xn,c + i);
    ddradd(&sum,dVar2);
    ddlmul(&xn,&x);
  }
  dVar2 = dlmul(xn,c + i);
  ddradd(&sum,dVar2);
  return (double)CONCAT44(sum._0_4_,sum._4_4_);
}


// ===== srand @ 00030c64

/* Mark Williams C libc 3.0.9: rand.o */

void srand(uint n)

{
  LONG_00037cb8 = (ulong)n;
  return;
}


// ===== rand @ 00030c78

/* Mark Williams C libc 3.0.9: rand.o */

int rand(void)

{
  long lVar1;
  
  lVar1 = lrmul(LONG_00037cb8,0x19660d);
  LONG_00037cb8 = lVar1 + 0x361962eb;
  return (uint)(lVar1 + 0x361962eb >> 0x11) & 0x7fff;
}


// ===== setjmp @ 00030cb2

/* Mark Williams C libc 3.0.9: setjmp.o */

int setjmp(long *env)

{
  long unaff_D3;
  long unaff_D4;
  long unaff_D5;
  long unaff_D6;
  long unaff_D7;
  long unaff_A3;
  long unaff_A4;
  long unaff_A5;
  long unaff_A6;
  long in_stack_00000000;
  
  *env = unaff_D3;
  env[1] = unaff_D4;
  env[2] = unaff_D5;
  env[3] = unaff_D6;
  env[4] = unaff_D7;
  env[5] = in_stack_00000000;
  env[6] = unaff_A3;
  env[7] = unaff_A4;
  env[8] = unaff_A5;
  env[9] = unaff_A6;
  env[10] = (long)register_SP;
  return 0;
}


// ===== longjmp @ 00030cc0

/* Mark Williams C libc 3.0.9: setjmp.o */

void longjmp(long *env,int rval)

{
  *(long *)env[10] = env[5];
  return;
}


// ===== strcat @ 00030cd0

/* Mark Williams C libc 3.0.9: strcat.o */

char * strcat(char *s1,char *s2)

{
  char cVar1;
  char *pcVar2;
  char *pcVar3;
  
  pcVar2 = s1;
  do {
    pcVar3 = pcVar2;
    pcVar2 = pcVar3 + 1;
  } while (*pcVar3 != '\0');
  do {
    cVar1 = *s2;
    *pcVar3 = cVar1;
    pcVar3 = pcVar3 + 1;
    s2 = s2 + 1;
  } while (cVar1 != '\0');
  return s1;
}


// ===== strcmp @ 00030ce6

/* Mark Williams C libc 3.0.9: strcmp.o */

int strcmp(char *s1,char *s2)

{
  char cVar1;
  char cVar2;
  char cVar3;
  
  do {
    cVar2 = *s1;
    cVar1 = *s2;
    if ((char)(cVar2 - cVar1) != '\0') break;
    cVar3 = *s2;
    s2 = s2 + 1;
    s1 = s1 + 1;
  } while (cVar3 != '\0');
  return (int)(char)(cVar2 - cVar1);
}


// ===== strcpy @ 00030cfe

/* Mark Williams C libc 3.0.9: strcpy.o */

char * strcpy(char *s1,char *s2)

{
  char cVar1;
  char *pcVar2;
  
  pcVar2 = s1;
  do {
    cVar1 = *s2;
    *pcVar2 = cVar1;
    pcVar2 = pcVar2 + 1;
    s2 = s2 + 1;
  } while (cVar1 != '\0');
  return s1;
}


// ===== strlen @ 00030d0e

/* Mark Williams C libc 3.0.9: strlen.o */

int strlen(char *s)

{
  char cVar1;
  char *pcVar3;
  char *pcVar2;
  
  pcVar3 = s;
  do {
    pcVar2 = pcVar3 + 1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar2;
  } while (cVar1 != '\0');
  return ((int)pcVar2 - (int)s) + -1;
}


// ===== strncpy @ 00030d20

/* Mark Williams C libc 3.0.9: strncpy.o */

char * strncpy(char *s1,char *s2,int n)

{
  char cVar1;
  int iVar2;
  int iVar3;
  char *pcVar5;
  char *pcVar4;
  
  if (n != 0) {
    iVar2 = n + -1;
    pcVar5 = s1;
    do {
      cVar1 = *s2;
      pcVar4 = pcVar5 + 1;
      *pcVar5 = cVar1;
      if (cVar1 == '\0') break;
      iVar2 = iVar2 + -1;
      pcVar5 = pcVar4;
      s2 = s2 + 1;
    } while (iVar2 != -1);
    iVar3 = iVar2 + -1;
    if (0 < iVar2) {
      do {
        *pcVar4 = '\0';
        iVar3 = iVar3 + -1;
        pcVar4 = pcVar4 + 1;
      } while (iVar3 != -1);
    }
  }
  return s1;
}


// ===== toupper @ 00030d44

/* Mark Williams C libc 3.0.9: toupper.o */

int toupper(int c)

{
  if ((__ctype[c] & 3) != 0) {
    c = c & 0xffdf;
  }
  return c;
}


// ===== exit @ 00030d5e

/* Mark Williams C libc 3.0.9: exit.o */

void exit(int status)

{
  _finish();
  _exit(status);
  return;
}


// ===== _finish @ 00030d78

/* Mark Williams C libc 3.0.9: _finish.o */

void _finish(void)

{
  return;
}


// ===== peekw @ 00030d80

/* Mark Williams C libc 3.0.9: peekw.o */

int peekw(int *p)

{
  int iVar1;
  void *stack;
  
  stack = (void *)Super((void *)0x0);
  iVar1 = *p;
  Super(stack);
  return iVar1;
}


// ===== _exit @ 00030dae

/* Mark Williams C libc 3.0.9: _exit.o */

void _exit(int status)

{
                    /* WARNING: Subroutine does not return */
  Pterm(status);
}


// ===== close @ 00030dc2

/* Mark Williams C libc 3.0.9: close.o */

int close(int fd)

{
  int iVar2;
  long lVar1;
  
  if ((fd < 6) && (iVar2 = _getfhtype(fd), iVar2 == 0x43)) {
    return 0;
  }
  _setfhtype(fd,0x3f);
  lVar1 = Fclose(fd);
  lVar1 = _seterrno(lVar1);
  return (int)lVar1;
}


// ===== creat @ 00030e0e

/* Mark Williams C libc 3.0.9: creat.o */

int creat(char *name,int mode)

{
  ulong e;
  int iVar2;
  long lVar1;
  
  e = Fcreate(name,0);
  if (-1 < (long)e) {
    iVar2 = (int)e;
    e = (ulong)iVar2;
    if ((long)e < 0) {
      if ((-4 < (long)e) && (0x7fffffff < e)) {
        iVar2 = _aliasfh(iVar2);
        e = (ulong)iVar2;
      }
    }
    else {
      _setfhtype(iVar2,0x46);
    }
  }
  lVar1 = _seterrno(e);
  return (int)lVar1;
}


// ===== dup @ 00030e70

/* Mark Williams C libc 3.0.9: dup.o */

int dup(int fd)

{
  long lVar1;
  int fh;
  int fc;
  
  lVar1 = Fdup(fd);
  fh = (int)lVar1;
  if (fh < 0) {
    lVar1 = _seterrno((long)fh);
    fh = (int)lVar1;
  }
  else {
    fc = _getfhtype(fd);
    if (-1 < fc) {
      _setfhtype(fh,fc);
    }
  }
  return fh;
}


// ===== dup2 @ 00030ebe

/* Mark Williams C libc 3.0.9: dup2.o */

int dup2(int fd,int fd2)

{
  long lVar1;
  int fc;
  
  lVar1 = Fforce(fd2,fd);
  if (((int)lVar1 == 0) && (fc = _getfhtype(fd), -1 < fc)) {
    _setfhtype(fd2,fc);
    return fd2;
  }
  lVar1 = _seterrno((long)(int)lVar1);
  return (int)lVar1;
}


// ===== lseek @ 00030f16

/* Mark Williams C libc 3.0.9: lseek.o */

long lseek(int fd,long offset,SeekMode whence)

{
  long lVar1;
  
  lVar1 = Fseek(offset,fd,whence);
  lVar1 = _seterrno(lVar1);
  return lVar1;
}


// ===== open @ 00030f3e

/* Mark Williams C libc 3.0.9: open.o */

int open(char *name,OpenMode mode)

{
  ulong e;
  int iVar2;
  long lVar1;
  
  e = Fopen(name,mode);
  if (-1 < (long)e) {
    iVar2 = (int)e;
    e = (ulong)iVar2;
    if ((long)e < 0) {
      if ((-4 < (long)e) && (0x7fffffff < e)) {
        iVar2 = _aliasfh(iVar2);
        e = (ulong)iVar2;
      }
    }
    else {
      _setfhtype(iVar2,0x46);
    }
  }
  lVar1 = _seterrno(e);
  return (int)lVar1;
}


// ===== read @ 00030fa2

/* Mark Williams C libc 3.0.9: read.o */

int read(int fd,char *buf,int count)

{
  char cVar1;
  int iVar3;
  uint uVar4;
  long lVar2;
  int nread;
  char *pcVar6;
  char *pcVar5;
  bool bVar7;
  long jb [11];
  
  _etv_term_jbp = jb;
  iVar3 = setjmp(_etv_term_jbp);
  if (iVar3 == 0) {
    iVar3 = _getfhtype(fd);
    if (iVar3 == 0x43) {
      nread = 0;
      uVar4 = (uint)gConsoleLine.len;
      pcVar6 = gConsoleLine.text + (long)(int)(uint)gConsoleLine.maxLen + -2;
      do {
        bVar7 = SBORROW2(count,1);
        count = count - 1;
        pcVar5 = pcVar6;
        if (bVar7 != (long)((ulong)(uint)count << 0x10) < 0) break;
        bVar7 = SBORROW2(uVar4,1);
        uVar4 = uVar4 - 1;
        if (bVar7 != (long)((ulong)uVar4 << 0x10) < 0) {
          gConsoleLine.maxLen = 0x51;
          gConsoleLine.len = 0;
          lVar2 = Cconrs((char *)&gConsoleLine);
          iVar3 = (int)lVar2;
          if (iVar3 < 0) goto LAB_000310d4;
          Bconout(2,10);
          uVar4 = (uint)gConsoleLine.len;
          pcVar6 = gConsoleLine.text;
          gConsoleLine.text[(int)uVar4] = '\n';
        }
        pcVar5 = pcVar6 + 1;
        cVar1 = *pcVar6;
        if (cVar1 == '\x1a') {
          uVar4 = 0;
          break;
        }
        *buf = cVar1;
        nread = nread + 1;
        pcVar6 = pcVar5;
        buf = buf + 1;
      } while (cVar1 != '\n');
      gConsoleLine.maxLen = (char)pcVar5 + 0xa6;
      gConsoleLine.len = (byte)uVar4;
      _etv_term_jbp = (long *)0x0;
    }
    else {
      lVar2 = Fread(fd,(long)count,buf);
      iVar3 = (int)lVar2;
LAB_000310d4:
      _etv_term_jbp = (long *)0x0;
      lVar2 = _seterrno((long)iVar3);
      nread = (int)lVar2;
    }
  }
  else {
    _etv_term_jbp = (long *)0x0;
    errno = 0x20;
    nread = -1;
  }
  return nread;
}


// ===== unlink @ 000310f0

/* Mark Williams C libc 3.0.9: unlink.o */

int unlink(char *name)

{
  long lVar1;
  
  lVar1 = Fdelete(name);
  lVar1 = _seterrno(lVar1);
  return (int)lVar1;
}


// ===== write @ 0003110e

/* Mark Williams C libc 3.0.9: write.o */

int write(int fd,char *buf,int count)

{
  int iVar2;
  long lVar1;
  long jb [11];
  
  _etv_term_jbp = jb;
  iVar2 = setjmp(_etv_term_jbp);
  if (iVar2 == 0) {
    lVar1 = Fwrite(fd,(long)count,buf);
    _etv_term_jbp = (long *)0x0;
    lVar1 = _seterrno(lVar1);
    iVar2 = (int)lVar1;
  }
  else {
    _etv_term_jbp = (long *)0x0;
    errno = 0x20;
    iVar2 = -1;
  }
  return iVar2;
}


// ===== _getfhtype @ 00031174

/* Mark Williams C libc 3.0.9: _fhtype.o */

int _getfhtype(int fh)

{
  char cVar1;
  int iVar2;
  char *pcVar3;
  
  switch(fh) {
  case -3:
    iVar2 = 0x50;
    break;
  case -2:
    iVar2 = 0x41;
    break;
  case -1:
    iVar2 = 0x43;
    break;
  default:
    if (-1 < fh) {
      pcVar3 = _iovector;
      do {
        if (fh < 1) {
          if (*pcVar3 != '\0') {
            return (int)*pcVar3;
          }
          break;
        }
        cVar1 = *pcVar3;
        pcVar3 = pcVar3 + 1;
        fh = fh + -1;
      } while (cVar1 != '\0');
    }
    iVar2 = -1;
  }
  return iVar2;
}


// ===== _setfhtype @ 000311cc

/* Mark Williams C libc 3.0.9: _fhtype.o */

void _setfhtype(int fh,int fc)

{
  char cVar1;
  char *pcVar2;
  
  if (-1 < fh) {
    pcVar2 = _iovector;
    do {
      if (fh < 1) {
        if (*pcVar2 == '\0') {
          return;
        }
        *pcVar2 = (char)fc;
        return;
      }
      cVar1 = *pcVar2;
      pcVar2 = pcVar2 + 1;
      fh = fh + -1;
    } while (cVar1 != '\0');
  }
  return;
}


// ===== _aliasfh @ 00031200

/* Mark Williams C libc 3.0.9: _fhtype.o */

int _aliasfh(int fh)

{
  int iVar1;
  char cVar2;
  char *pcVar3;
  
  switch(fh) {
  case -3:
    cVar2 = 'P';
    break;
  case -2:
    cVar2 = 'A';
    break;
  case -1:
    cVar2 = 'C';
    break;
  default:
    return -0x25;
  }
  pcVar3 = _iovector;
  while( true ) {
    if (*pcVar3 == cVar2) {
      iVar1 = dup((int)pcVar3 - (int)_iovector);
      return iVar1;
    }
    if (*pcVar3 == '\0') break;
    pcVar3 = pcVar3 + 1;
  }
  return -0x23;
}


// ===== _seterrno @ 00031268

/* Mark Williams C libc 3.0.9: _seterrno.o */

long _seterrno(long e)

{
  if (e < 0) {
    errno = -(int)e;
    e = -1;
  }
  return e;
}


// ===== ddladd @ 0003128a

/* Mark Williams C libc 3.0.9: ddl.o */

double ddladd(double *left,double *right)

{
  double *extraout_A1;
  double dVar1;
  
  dVar1 = dadd(right,left);
  *extraout_A1 = dVar1;
  return dVar1;
}


// ===== ddlsub @ 00031292

/* Mark Williams C libc 3.0.9: ddl.o */

double ddlsub(double *left,double *right)

{
  double *extraout_A1;
  double dVar1;
  
  dVar1 = dsub(right,left);
  *extraout_A1 = dVar1;
  return dVar1;
}


// ===== ddldiv @ 0003129a

/* Mark Williams C libc 3.0.9: ddl.o */

double ddldiv(double *left,double *right)

{
  double *extraout_A1;
  double dVar1;
  
  dVar1 = ddiv(right,left);
  *extraout_A1 = dVar1;
  return dVar1;
}


// ===== ddlmul @ 000312a2

/* Mark Williams C libc 3.0.9: ddl.o */

double ddlmul(double *left,double *right)

{
  double *extraout_A1;
  double dVar1;
  
  dVar1 = dmul(right,left);
  *extraout_A1 = dVar1;
  return dVar1;
}


// ===== ddradd @ 000312c2

/* Mark Williams C libc 3.0.9: ddr.o */

double ddradd(double *left,double right)

{
  double *extraout_A1;
  double dVar1;
  
  dVar1 = dadd(&right,left);
  *extraout_A1 = dVar1;
  return dVar1;
}


// ===== ddrsub @ 000312ca

/* Mark Williams C libc 3.0.9: ddr.o */

double ddrsub(double *left,double right)

{
  double *extraout_A1;
  double dVar1;
  
  dVar1 = dsub(&right,left);
  *extraout_A1 = dVar1;
  return dVar1;
}


// ===== ddrdiv @ 000312d2

/* Mark Williams C libc 3.0.9: ddr.o */

double ddrdiv(double *left,double right)

{
  double *extraout_A1;
  double dVar1;
  
  dVar1 = ddiv(&right,left);
  *extraout_A1 = dVar1;
  return dVar1;
}


// ===== ddrmul @ 000312da

/* Mark Williams C libc 3.0.9: ddr.o */

double ddrmul(double *left,double right)

{
  double *extraout_A1;
  double dVar1;
  
  dVar1 = dmul(&right,left);
  *extraout_A1 = dVar1;
  return dVar1;
}


// ===== dladd @ 000312fa

/* Mark Williams C libc 3.0.9: dl.o */

double dladd(double left,double *right)

{
  double dVar1;
  
  dVar1 = dadd(right,&left);
  return dVar1;
}


// ===== dlsub @ 00031302

/* Mark Williams C libc 3.0.9: dl.o */

double dlsub(double left,double *right)

{
  double dVar1;
  
  dVar1 = dsub(right,&left);
  return dVar1;
}


// ===== dldiv @ 0003130a

/* Mark Williams C libc 3.0.9: dl.o */

double dldiv(double left,double *right)

{
  double dVar1;
  
  dVar1 = ddiv(right,&left);
  return dVar1;
}


// ===== dlmul @ 00031312

/* Mark Williams C libc 3.0.9: dl.o */

double dlmul(double left,double *right)

{
  double dVar1;
  
  dVar1 = dmul(right,&left);
  return dVar1;
}


// ===== dmul @ 0003132e

/* *A0 * *A1 -> D0:D1. Uses D0-D7. */

double dmul(double *a,double *b)

{
  ulong uVar1;
  ulong uVar2;
  ulong uVar3;
  uint uVar4;
  ulong uVar5;
  ulong uVar6;
  ulong uVar7;
  long lVar8;
  uint uVar9;
  uint3 uVar10;
  uint uVar11;
  uint uVar12;
  ulong uVar13;
  ulong uVar14;
  ulong uVar15;
  long lVar16;
  long lVar17;
  long lVar18;
  long lVar19;
  ulong uVar20;
  long lVar21;
  uint uVar22;
  uint uVar23;
  ulong uVar24;
  uint uVar25;
  int iVar26;
  bool bVar27;
  
  uVar1 = *(ulong *)a;
  uVar2 = *(ulong *)b;
  uVar11 = (uint)(uVar1 >> 0x10);
  uVar9 = (uint)(uVar2 >> 0x10);
  uVar4 = (uVar9 ^ uVar11) & 0x8000;
  uVar11 = uVar11 & 0x7f80;
  if (((uVar1 & 0x7f800000) == 0) || (uVar9 = uVar9 & 0x7f80, (uVar2 & 0x7f800000) == 0)) {
    return 0.0;
  }
  if ((uVar11 != 0x7f80) && (uVar9 != 0x7f80)) {
    uVar9 = uVar9 + uVar11;
    uVar11 = uVar9 + 0xc000;
    if (uVar9 < 0x4000) {
      return 0.0;
    }
    if (uVar11 < 0x8001) {
      uVar10 = (uint3)uVar1 | 0x800000;
      uVar6 = CONCAT31((uint3)uVar1,*(undefined1 *)((long)a + 4));
      uVar7 = CONCAT31((uint3)uVar2,*(undefined1 *)((long)b + 4));
      uVar23 = *(uint *)((long)b + 5);
      uVar24 = (ulong)uVar23 * (uVar6 & 0xffff);
      uVar20 = CONCAT31(CONCAT21(uVar23,*(undefined1 *)((long)a + 5)),*(undefined1 *)((long)a + 6));
      uVar13 = (uVar20 & 0xffff) * (uVar7 & 0xffff);
      uVar1 = uVar13 + uVar24;
      uVar5 = (ulong)(uVar10 >> 8);
      uVar14 = (ulong)*(byte *)((long)b + 7) * 0x100 * uVar5;
      uVar3 = uVar14 + uVar1;
      uVar2 = (ulong)(((uint3)uVar2 | 0x800000) >> 8);
      uVar15 = (ulong)*(byte *)((long)a + 7) * 0x100 * uVar2;
      lVar16 = (uVar20 & 0xffff) * uVar2;
      uVar25 = (uint)(uVar15 + uVar3 >> 0x10);
      lVar8 = lVar16 + CONCAT22((uint)CARRY4(uVar13,uVar24) + (uint)CARRY4(uVar14,uVar1) +
                                (uint)CARRY4(uVar15,uVar3),uVar25);
      lVar21 = uVar23 * uVar5;
      lVar19 = lVar21 + lVar8;
      uVar7 = uVar7 & 0xffff;
      lVar17 = (uVar6 & 0xffff) * uVar7;
      lVar18 = lVar17 + lVar19;
      iVar26 = (int)lVar18;
      uVar22 = (uint)((ulong)lVar18 >> 0x10);
      uVar12 = (uint)(uVar10 >> 8);
      lVar18 = uVar12 * uVar7;
      lVar8 = lVar18 + CONCAT22((uint)CARRY2((uint)lVar16,uVar25) +
                                (uint)CARRY2((uint)lVar21,(uint)lVar8) +
                                (uint)CARRY2((uint)lVar17,(uint)lVar19),uVar22);
      lVar19 = (uVar6 & 0xffff) * uVar2;
      uVar1 = lVar19 + lVar8;
      uVar23 = (uint)uVar1;
      uVar2 = uVar2 * uVar12 +
              CONCAT22((uint)CARRY2((uint)lVar18,uVar22) + (uint)CARRY2((uint)lVar19,(uint)lVar8),
                       (int)(uVar1 >> 0x10));
      if (-1 < (long)uVar2) {
        bVar27 = iVar26 < 0;
        iVar26 = iVar26 << 1;
        uVar23 = uVar23 << 1 | (uint)bVar27;
        uVar2 = CONCAT22((int)(uVar2 >> 0x10) * 2 | (uint)((uVar2 & 0x8000) != 0),
                         (int)uVar2 << 1 | (uint)((uVar1 & 0x8000) != 0));
        bVar27 = uVar11 < 0x80;
        uVar11 = uVar9 + 0xbf80;
        if (bVar27) {
          return 0.0;
        }
      }
      if (-1 < (int)uVar11) {
        uVar10 = (uint3)(CONCAT22(uVar23,iVar26) >> 8);
        uVar9 = (uint)((uVar2 & 0x7fffffff) >> 8);
        return (double)CONCAT44(CONCAT22(uVar9,uVar4 | uVar11 | (byte)((uVar2 & 0x7fffffff) >> 0x18)
                                        ) << 0x10 | (ulong)uVar9,
                                CONCAT31(uVar10,(char)uVar2) << 0x18 | (ulong)uVar10);
      }
    }
  }
  return (double)CONCAT44((ulong)((int)uVar4 < 0) << 0x1f | 0x7fffffff,0xffffffff);
}


// ===== dradd @ 00031468

/* Mark Williams C libc 3.0.9: dr.o */

double dradd(double left,double right)

{
  double dVar1;
  
  dVar1 = dadd(&right,&left);
  return dVar1;
}


// ===== drsub @ 00031470

/* Mark Williams C libc 3.0.9: dr.o */

double drsub(double left,double right)

{
  double dVar1;
  
  dVar1 = dsub(&right,&left);
  return dVar1;
}


// ===== drdiv @ 00031478

/* Mark Williams C libc 3.0.9: dr.o */

double drdiv(double left,double right)

{
  double dVar1;
  
  dVar1 = ddiv(&right,&left);
  return dVar1;
}


// ===== drmul @ 00031480

/* Mark Williams C libc 3.0.9: dr.o */

double drmul(double left,double right)

{
  double dVar1;
  
  dVar1 = dmul(&right,&left);
  return dVar1;
}


// ===== dicvt @ 0003149c

/* Mark Williams C libc 3.0.9: dxcvt.o */

double dicvt(int i)

{
  uint uVar1;
  ulong uVar2;
  ulong uVar3;
  uint uVar4;
  
  uVar4 = 0;
  uVar2 = (ulong)i;
  if (uVar2 == 0) {
    return 0.0;
  }
  if ((long)uVar2 < 0) {
    uVar4 = 0x100;
    uVar2 = -uVar2;
  }
  uVar4 = uVar4 | 0xa1;
  do {
    uVar3 = uVar2;
    uVar4 = uVar4 - 1;
    uVar2 = uVar3 << 1;
  } while (-1 < (long)uVar3);
  uVar2 = uVar3 & 0x7fffffff;
  uVar1 = (uint)(uVar2 >> 8);
  return (double)((ulonglong)
                  CONCAT42(CONCAT22(uVar1,uVar4 * 0x80 | (uint)(byte)(uVar2 >> 0x18)) << 0x10 |
                           (ulong)uVar1,
                           (uint)((uVar2 >> 7 & 1) != 0) << 0xf |
                           ((uint)((uVar2 >> 6 & 1) != 0) << 0xf |
                           ((uint)((uVar2 >> 5 & 1) != 0) << 0xf |
                           ((uint)((uVar2 >> 4 & 1) != 0) << 0xf |
                           ((uint)((uVar2 >> 3 & 1) != 0) << 0xf |
                           ((uint)((uVar2 >> 2 & 1) != 0) << 0xf |
                           ((uint)((uVar2 >> 1 & 1) != 0) << 0xf | (uint)((uVar3 & 1) != 0) << 0xe)
                           >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) << 0x10);
}


// ===== ducvt @ 000314a6

/* Mark Williams C libc 3.0.9: dxcvt.o */

double ducvt(uint u)

{
  uint uVar1;
  ulong uVar2;
  ulong uVar3;
  int iVar4;
  
  if (u == 0) {
    return 0.0;
  }
  iVar4 = 0xa1;
  uVar3 = (ulong)u;
  do {
    uVar2 = uVar3;
    iVar4 = iVar4 + -1;
    uVar3 = uVar2 << 1;
  } while (-1 < (long)uVar2);
  uVar3 = uVar2 & 0x7fffffff;
  uVar1 = (uint)(uVar3 >> 8);
  return (double)((ulonglong)
                  CONCAT42(CONCAT22(uVar1,iVar4 * 0x80 | (uint)(byte)(uVar3 >> 0x18)) << 0x10 |
                           (ulong)uVar1,
                           (uint)((uVar3 >> 7 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 6 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 5 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 4 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 3 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 2 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 1 & 1) != 0) << 0xf | (uint)((uVar2 & 1) != 0) << 0xe)
                           >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) << 0x10);
}


// ===== dlcvt @ 000314b2

/* Mark Williams C libc 3.0.9: dxcvt.o */

double dlcvt(long l)

{
  uint uVar1;
  ulong uVar2;
  ulong uVar3;
  uint uVar4;
  
  uVar4 = 0;
  if (l == 0) {
    return 0.0;
  }
  if (l < 0) {
    uVar4 = 0x100;
    l = -l;
  }
  uVar4 = uVar4 | 0xa1;
  do {
    uVar2 = l;
    uVar4 = uVar4 - 1;
    l = uVar2 << 1;
  } while (-1 < (long)uVar2);
  uVar3 = uVar2 & 0x7fffffff;
  uVar1 = (uint)(uVar3 >> 8);
  return (double)((ulonglong)
                  CONCAT42(CONCAT22(uVar1,uVar4 * 0x80 | (uint)(byte)(uVar3 >> 0x18)) << 0x10 |
                           (ulong)uVar1,
                           (uint)((uVar3 >> 7 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 6 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 5 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 4 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 3 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 2 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 1 & 1) != 0) << 0xf | (uint)((uVar2 & 1) != 0) << 0xe)
                           >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) << 0x10);
}


// ===== dvcvt @ 00031502

/* Mark Williams C libc 3.0.9: dxcvt.o */

double dvcvt(ulong u)

{
  uint uVar1;
  ulong uVar2;
  ulong uVar3;
  int iVar4;
  
  if (u == 0) {
    return 0.0;
  }
  iVar4 = 0xa1;
  do {
    uVar2 = u;
    iVar4 = iVar4 + -1;
    u = uVar2 << 1;
  } while (-1 < (long)uVar2);
  uVar3 = uVar2 & 0x7fffffff;
  uVar1 = (uint)(uVar3 >> 8);
  return (double)((ulonglong)
                  CONCAT42(CONCAT22(uVar1,iVar4 * 0x80 | (uint)(byte)(uVar3 >> 0x18)) << 0x10 |
                           (ulong)uVar1,
                           (uint)((uVar3 >> 7 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 6 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 5 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 4 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 3 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 2 & 1) != 0) << 0xf |
                           ((uint)((uVar3 >> 1 & 1) != 0) << 0xf | (uint)((uVar2 & 1) != 0) << 0xe)
                           >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) << 0x10);
}


// ===== frexp @ 0003150c

/* Mark Williams C libc 3.0.9: frexp.o */

double frexp(double d,int *ep)

{
  *ep = (uint)((d._0_4_ & 0x7f800000) >> 0x17) - 0x80;
  return (double)(CONCAT44(d._0_4_ & 0x7f800000 ^ d._0_4_,d._4_4_) | 0x4000000000000000);
}


// ===== ircmp @ 00031534

/* Mark Williams C libc 3.0.9: ixcmp.o */

int ircmp(double left,double right)

{
  if ((longlong)left < 0) {
    if (-1 < (longlong)right) {
      return -1;
    }
    if (right._0_4_ < left._0_4_) {
      return -1;
    }
    if (left._0_4_ == right._0_4_) {
      if (right._4_4_ < left._4_4_) {
        return -1;
      }
      if (left._4_4_ == right._4_4_) {
        return 0;
      }
    }
  }
  else if ((long)left._0_4_ <= (long)right._0_4_) {
    if (left._0_4_ == right._0_4_) {
      if (right._4_4_ < left._4_4_) {
        return 1;
      }
      if (left._4_4_ == right._4_4_) {
        return 0;
      }
    }
    return -1;
  }
  return 1;
}


// ===== ilcmp @ 0003153a

/* Mark Williams C libc 3.0.9: ixcmp.o */

int ilcmp(double left,double *right)

{
  ulong uVar1;
  
  if ((longlong)left < 0) {
    uVar1 = *(ulong *)right;
    if (-1 < (long)uVar1) {
      return -1;
    }
    if (uVar1 < left._0_4_) {
      return -1;
    }
    if (left._0_4_ == uVar1) {
      if (*(ulong *)((long)right + 4) < left._4_4_) {
        return -1;
      }
      if (left._4_4_ == *(ulong *)((long)right + 4)) {
        return 0;
      }
    }
  }
  else if ((long)left._0_4_ <= (long)*(ulong *)right) {
    if (left._0_4_ == *(ulong *)right) {
      if (*(ulong *)((long)right + 4) < left._4_4_) {
        return 1;
      }
      if (left._4_4_ == *(ulong *)((long)right + 4)) {
        return 0;
      }
    }
    return -1;
  }
  return 1;
}


// ===== ldexp @ 00031578

/* Mark Williams C libc 3.0.9: ldexp.o */

double ldexp(double m,int e)

{
  int iVar1;
  ulong uVar2;
  uint uVar3;
  
  uVar2 = (ulong)((ulonglong)m >> 0x20);
  if (uVar2 == 0) {
    return 0.0;
  }
  if ((m._0_2_ & 0x7f80) != 0x7f80) {
    uVar3 = (m._0_2_ & 0x7f80) >> 7;
    iVar1 = e + uVar3;
    if (iVar1 == 0 || SCARRY2(e,uVar3) != iVar1 < 0) {
      return 0.0;
    }
    if (iVar1 < 0x100) {
      return (double)CONCAT44((ulong)(m._0_2_ & 0x807f | iVar1 * 0x80) << 0x10 | uVar2 & 0xffff,
                              m._4_4_);
    }
  }
  return (double)CONCAT44(uVar2 | 0x7fffffff,0xffffffff);
}


// ===== modf @ 000315bc

/* Mark Williams C libc 3.0.9: modf.o */

double modf(double d,double *ip)

{
  int iVar1;
  double dVar2;
  short exp;
  double *ipOut;
  
  ipOut = ip;
  frexp(d,&exp);
  if (0x37 < exp) {
    *(undefined4 *)ipOut = d._0_4_;
    *(undefined4 *)((long)ipOut + 4) = d._4_4_;
    return 0.0;
  }
  if (exp < 1) {
    iVar1 = ilcmp(d,(double *)kModfZero);
    if (iVar1 < 0) {
      *(undefined4 *)ipOut = 0xc0800000;
      *(undefined4 *)((long)ipOut + 4) = 0;
      dVar2 = dladd(d,(double *)kModfOne);
      return dVar2;
    }
    *(undefined4 *)ipOut = 0;
    *(undefined4 *)((long)ipOut + 4) = 0;
  }
  else {
    iVar1 = ilcmp(d,(double *)kModfZero);
    if (-1 < iVar1) {
      dVar2 = modfs(d,ipOut,exp);
      return dVar2;
    }
    d = modfs(-d,ipOut,exp);
    iVar1 = ilcmp(d,(double *)kModfZero);
    if (iVar1 != 0) {
      dVar2 = dlsub(-(double)CONCAT62(CONCAT42(*(undefined4 *)ipOut,
                                               (int)((ulong)*(undefined4 *)((long)ipOut + 4) >> 0x10
                                                    )),(int)*(undefined4 *)((long)ipOut + 4)),
                    (double *)kModfOne);
      *ipOut = dVar2;
      dVar2 = dlsub(512.0,&d);
      return dVar2;
    }
    *(ulong *)ipOut = *(ulong *)ipOut ^ 0x80000000;
    *(undefined4 *)((long)ipOut + 4) = *(undefined4 *)((long)ipOut + 4);
  }
  return d;
}


// ===== modfs @ 00031736

/* Mark Williams C libc 3.0.9: modfs.o */

double modfs(double d,double *dp,int e)

{
  bool bVar1;
  ulong uVar2;
  ulong uVar3;
  int iVar4;
  int iVar5;
  ulong uVar6;
  ulong uVar7;
  
  iVar5 = e + -1;
  uVar6 = 0xff000000;
  uVar7 = 0;
  iVar4 = iVar5;
  do {
    uVar2 = uVar6 & 1;
    uVar6 = (long)uVar6 >> 1;
    uVar7 = (ulong)(uVar2 != 0) << 0x1f | uVar7 >> 1;
    iVar4 = iVar4 + -1;
  } while (iVar4 != -1);
  uVar2 = uVar6 & d._0_4_ ^ d._0_4_;
  *(ulong *)dp = uVar6 & d._0_4_;
  *(ulong *)((long)dp + 4) = uVar7 & d._4_4_;
  uVar7 = uVar7 & d._4_4_ ^ d._4_4_;
  if ((uVar7 != 0) || (uVar3 = 0, uVar6 = 0, uVar2 != 0)) {
    do {
      uVar3 = uVar7 << 1;
      uVar2 = uVar2 << 1 | (ulong)((long)uVar7 < 0);
      iVar5 = iVar5 + -1;
      uVar7 = uVar3;
    } while (iVar5 != -1);
    iVar5 = 0x80;
    for (; (uVar2 & 0x800000) == 0; uVar2 = (uVar2 & 0xff7fffff) << 1 | (ulong)bVar1) {
      iVar5 = iVar5 + -1;
      bVar1 = (long)uVar3 < 0;
      uVar3 = uVar3 << 1;
    }
    uVar6 = (ulong)(uint)(iVar5 << 7) << 0x10 | uVar2 & 0xff7fffff;
  }
  return (double)CONCAT44(uVar6,uVar3);
}


// ===== lldiv @ 0003179c

/* Mark Williams C libc 3.0.9: ldiv.o */

long lldiv(long num,long *den)

{
  ulong uVar1;
  ulong den_00;
  char *extraout_A1;
  
  uVar1 = num;
  if (num < 0) {
    uVar1 = -num;
  }
  den_00 = *den;
  if ((long)den_00 < 0) {
    den_00 = -den_00;
  }
  uVar1 = vdiv(uVar1,den_00);
  if (num < 0) {
    if (*extraout_A1 < '\0') {
      return uVar1;
    }
  }
  else if (-1 < *extraout_A1) {
    return uVar1;
  }
  return -uVar1;
}


// ===== lrdiv @ 000317a2

/* Mark Williams C libc 3.0.9: ldiv.o */

long lrdiv(long num,long den)

{
  ulong uVar1;
  char *extraout_A1;
  
  uVar1 = num;
  if (num < 0) {
    uVar1 = -num;
  }
  if (den < 0) {
    den = -den;
  }
  uVar1 = vdiv(uVar1,den);
                    /* A1 = &den, which vdiv leaves alone (the decompiler shows *extraout_A1):
                       quotient sign = sign(num) xor sign(den) */
  if (num < 0) {
    if (*extraout_A1 < '\0') {
      return uVar1;
    }
  }
  else if (-1 < *extraout_A1) {
    return uVar1;
  }
  return -uVar1;
}


// ===== vrdiv @ 000317d2

/* Mark Williams C libc 3.0.9: ldiv.o */

ulong vrdiv(ulong num,ulong den)

{
  ulong uVar1;
  
  uVar1 = vdiv(num,den);
  return uVar1;
}


// ===== vldiv @ 000317d8

/* Mark Williams C libc 3.0.9: ldiv.o */

ulong vldiv(ulong num,ulong *den)

{
  ulong uVar1;
  
  uVar1 = vdiv(num,*den);
  return uVar1;
}


// ===== llrem @ 000317ec

/* Mark Williams C libc 3.0.9: ldiv.o */

long llrem(long num,long *den)

{
  long lVar1;
  ulong num_00;
  long extraout_D1;
  ulong den_00;
  
  den_00 = *den;
  if ((long)den_00 < 0) {
    den_00 = -den_00;
  }
  num_00 = num;
  if (num < 0) {
    num_00 = -num;
  }
  vdiv(num_00,den_00);
  lVar1 = extraout_D1;
  if ((extraout_D1 != 0) && (num < 0)) {
    lVar1 = -extraout_D1;
  }
  return lVar1;
}


// ===== lrrem @ 000317f2

/* Mark Williams C libc 3.0.9: ldiv.o */

long lrrem(long num,long den)

{
  long lVar1;
  ulong num_00;
  long extraout_D1;
  
  if (den < 0) {
    den = -den;
  }
  num_00 = num;
  if (num < 0) {
    num_00 = -num;
  }
  vdiv(num_00,den);
  lVar1 = extraout_D1;
  if ((extraout_D1 != 0) && (num < 0)) {
    lVar1 = -extraout_D1;
  }
  return lVar1;
}


// ===== vrrem @ 0003181a

/* Mark Williams C libc 3.0.9: ldiv.o */

ulong vrrem(ulong num,ulong den)

{
  ulong extraout_D1;
  
  vdiv(num,den);
  return extraout_D1;
}


// ===== vlrem @ 00031820

/* Mark Williams C libc 3.0.9: ldiv.o */

ulong vlrem(ulong num,ulong *den)

{
  ulong extraout_D1;
  
  vdiv(num,*den);
  return extraout_D1;
}


// ===== vdiv @ 00031836

/* D1 / D2 -> quotient D0, remainder D1. Returns by JMP (A0), not RTS. */

ulong vdiv(ulong num,ulong den)

{
  ulong uVar1;
  ulong uVar2;
  bool bVar3;
  bool bVar4;
  
  uVar2 = 0xffffffff;
  if (den == 0) {
    return 0;
  }
  while( true ) {
    if (num <= den) goto LAB_0003184c;
    bVar4 = (long)den < 0;
    den = den << 1;
    bVar3 = true;
    if (bVar4) break;
    uVar2 = uVar2 >> 1;
  }
  do {
    den = (ulong)bVar3 << 0x1f | den >> 1;
LAB_0003184c:
    bVar4 = num < den;
    uVar1 = num - den;
    num = uVar1;
    if (bVar4) {
      num = den + uVar1;
    }
    bVar3 = (uVar2 & 0x80000000) != 0;
    uVar2 = uVar2 << 1 | (ulong)(bVar4 && CARRY4(den,uVar1));
  } while (!bVar3);
  return ~uVar2;
}


// ===== llmul @ 0003185a

/* Mark Williams C libc 3.0.9: lmul.o */

long llmul(long l1,long *lp2)

{
  ulong uVar1;
  ulong uVar2;
  
  uVar1 = *lp2;
  uVar2 = uVar1;
  if ((long)uVar1 < 0) {
    uVar2 = -uVar1;
  }
  if (l1 < 0) {
    l1 = -l1;
    uVar1 = -uVar1;
  }
  uVar2 = vmul(uVar2,l1);
  if ((long)uVar1 < 0) {
    uVar2 = -uVar2;
  }
  return uVar2;
}


// ===== lrmul @ 00031862

/* Mark Williams C libc 3.0.9: lmul.o */

long lrmul(long l1,long l2)

{
  ulong uVar1;
  
  uVar1 = l2;
  if (l2 < 0) {
    uVar1 = -l2;
  }
  if (l1 < 0) {
    l1 = -l1;
    l2 = -l2;
  }
  uVar1 = vmul(uVar1,l1);
  if (l2 < 0) {
    uVar1 = -uVar1;
  }
  return uVar1;
}


// ===== vlmul @ 00031886

/* Mark Williams C libc 3.0.9: lmul.o */

ulong vlmul(ulong u1,ulong *up2)

{
  ulong uVar1;
  
  uVar1 = *up2;
  return (uVar1 & 0xffff) * (u1 & 0xffff) +
         ((uVar1 >> 0x10) * (u1 & 0xffff) + (uVar1 & 0xffff) * (u1 >> 0x10)) * 0x10000;
}


// ===== vrmul @ 0003188e

/* Mark Williams C libc 3.0.9: lmul.o */

ulong vrmul(ulong u1,ulong u2)

{
  return (u2 & 0xffff) * (u1 & 0xffff) +
         ((u2 >> 0x10) * (u1 & 0xffff) + (u2 & 0xffff) * (u1 >> 0x10)) * 0x10000;
}


// ===== vmul @ 00031896

/* D1 * D2 -> D0 (unsigned). Returns by JMP (A0), not RTS. */

ulong vmul(ulong u1,ulong u2)

{
  return (u1 & 0xffff) * (u2 & 0xffff) +
         ((u1 >> 0x10) * (u2 & 0xffff) + (u1 & 0xffff) * (u2 >> 0x10)) * 0x10000;
}


// ===== idcvt @ 000318b0

/* Mark Williams C libc 3.0.9: xdcvt.o */

int idcvt(double d)

{
  ulong uVar1;
  int iVar2;
  long extraout_D1;
  
  uVar1 = MaybeDoubleToIntCore(d._0_2_,d._2_4_);
  if (0xf < (uint)extraout_D1) {
    return -0x8000;
  }
  iVar2 = (int)((uVar1 >> 0x10) >> ((ulong)-((uint)extraout_D1 - 0x10) & 0x3f));
  if (extraout_D1 < 0) {
    iVar2 = -iVar2;
  }
  return iVar2;
}


// ===== udcvt @ 000318d2

/* Mark Williams C libc 3.0.9: xdcvt.o */

uint udcvt(double d)

{
  int iVar1;
  uint uVar3;
  ulong uVar2;
  long extraout_D1;
  undefined1 in_NF;
  
  uVar2 = MaybeDoubleToIntCore(d._0_2_,d._2_4_);
                    /* N flag = sign of d (tst.l D1 in MaybeDoubleToIntCore; in_NF in the
                       decompile): negative -> 0 */
  if ((bool)in_NF) {
    return 0;
  }
  iVar1 = (int)extraout_D1 + -0x10;
  if (iVar1 != 0 && 0xf < (int)extraout_D1) {
    return 0xffff;
  }
  uVar3 = (uint)((uVar2 >> 0x10) >> ((ulong)(uint)-iVar1 & 0x3f));
  if (extraout_D1 < 0) {
    uVar3 = -uVar3;
  }
  return uVar3;
}


// ===== vdcvt @ 000318e4

/* Mark Williams C libc 3.0.9: xdcvt.o */

ulong vdcvt(double d)

{
  int iVar1;
  ulong uVar2;
  long extraout_D1;
  undefined1 in_NF;
  
  uVar2 = MaybeDoubleToIntCore(d._0_2_,d._2_4_);
                    /* N flag = sign of d (tst.l D1 in MaybeDoubleToIntCore; in_NF in the
                       decompile): negative -> 0 */
  if ((bool)in_NF) {
    return 0;
  }
  iVar1 = (int)extraout_D1 + -0x20;
  if (iVar1 != 0 && 0x1f < (int)extraout_D1) {
    return 0xffffffff;
  }
  uVar2 = uVar2 >> ((ulong)(uint)-iVar1 & 0x3f);
  if (extraout_D1 < 0) {
    uVar2 = -uVar2;
  }
  return uVar2;
}


// ===== ldcvt @ 000318f8

/* Mark Williams C libc 3.0.9: xdcvt.o */

long ldcvt(double d)

{
  ulong uVar1;
  long extraout_D1;
  
  uVar1 = MaybeDoubleToIntCore(d._0_2_,d._2_4_);
  if (0x1f < (uint)extraout_D1) {
    return -0x80000000;
  }
  uVar1 = uVar1 >> ((ulong)-((uint)extraout_D1 - 0x20) & 0x3f);
  if (extraout_D1 < 0) {
    uVar1 = -uVar1;
  }
  return uVar1;
}


// ===== MaybeDoubleToIntCore @ 00031910

/* MWC soft-float internal (idcvt / udcvt / vdcvt / ldcvt do lea cont(PC),A0; bra here): unpacks the
   double on the stack (DEC-style: sign, 8-bit exponent bias 0x80, mantissa 0.1mmm with hidden bit).
   Returns 0 when exponent <= 0x80 (|x| < 1); else D0 = 0x80000000 | (signExp & 0x7F) << 24 | mantHi
   >> 8 and D1 = exponent - 0x80 (the integer bit count) with the sign in bit 31, and jmp (A0) to
   the continuation, which shifts D0 right by 32 - D1 (RETURN override on the jmp,
   ApplyPointerAndSwitchFixes.java). */

ulong MaybeDoubleToIntCore(ushort signExp,ulong mantHi)

{
  ulong uVar1;
  
  uVar1 = (ulong)signExp;
  if ((int)signExp < 0) {
    uVar1 = (ulong)(signExp & 0x7fff) | 0x80000000;
  }
  if ((uint)((long)uVar1 >> 7) < 0x81) {
    return 0;
  }
  return ((ulong)(((long)uVar1 >> 6 & 1U) != 0) << 0x1f |
         ((ulong)(((long)uVar1 >> 5 & 1U) != 0) << 0x1f |
         ((ulong)(((long)uVar1 >> 4 & 1U) != 0) << 0x1f |
         ((ulong)(((long)uVar1 >> 3 & 1U) != 0) << 0x1f |
         ((ulong)(((long)uVar1 >> 2 & 1U) != 0) << 0x1f |
         ((ulong)(((long)uVar1 >> 1 & 1U) != 0) << 0x1f |
         ((ulong)((uVar1 & 1) != 0) << 0x1f | mantHi >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1) >> 1
         | 0x80000000;
}


// ===== strchr @ 00031954

/* Mark Williams C libc 3.0.9: strchr.o */

char * strchr(char *s,int c)

{
  char cVar1;
  
  do {
    if ((char)c == *s) {
      return s;
    }
    cVar1 = *s;
    s = s + 1;
  } while (cVar1 != '\0');
  return (char *)0x0;
}


// ===== dsub @ 00031984

/* *A1 - *A0 -> D0:D1. Uses D0-D7. */

double dsub(double *a,double *b)

{
  long lVar1;
  byte bVar2;
  bool bVar3;
  ulong uVar4;
  ulong uVar5;
  uint uVar6;
  ulong uVar7;
  ulong uVar8;
  uint uVar9;
  uint uVar11;
  ulong uVar10;
  ulong uVar12;
  uint uVar13;
  uint uVar14;
  
  uVar10 = *(ulong *)a;
  if (uVar10 == 0) {
    return *b;
  }
  lVar1 = *(long *)b;
  if (lVar1 == 0) {
    return -(double)CONCAT44(uVar10,*(undefined4 *)((long)a + 4));
  }
  uVar8 = *(ulong *)((long)a + 4);
  uVar12 = *(ulong *)((long)b + 4);
  uVar4 = uVar10 * 2;
  uVar9 = (uint)((long)(uVar10 ^ 0x80000000) < 0) << 0xf;
  uVar10 = lVar1 * 2;
  uVar6 = (uint)(lVar1 < 0) << 0xf;
  uVar5 = uVar4;
  uVar7 = uVar8;
  uVar14 = uVar6;
  if ((uVar4 <= uVar10) && ((uVar4 != uVar10 || (uVar8 < uVar12)))) {
    uVar5 = uVar10;
    uVar7 = uVar12;
    uVar10 = uVar4;
    uVar12 = uVar8;
    uVar14 = uVar9;
    uVar9 = uVar6;
  }
  uVar6 = (uint)(uVar5 >> 0x10);
  uVar11 = (uint)(uVar10 >> 0x10);
  uVar10 = (((ulong)(uVar11 & 0xff00 ^ uVar11) | 0x100) << 0x10 | uVar10 & 0xffff) >> 1;
  uVar13 = uVar6 >> 8;
  if (uVar13 == 0xff) {
LAB_00031a4c:
    uVar10 = 0x7fffffff;
    uVar8 = 0xffffffff;
  }
  else {
    if (uVar9 != uVar14) {
      uVar10 = ~uVar10;
      uVar12 = -uVar12;
      if (uVar12 == 0) {
        uVar10 = uVar10 + 1;
      }
    }
    uVar14 = (uVar11 >> 8) - uVar13;
    if (uVar14 != 0) {
      uVar14 = ~uVar14;
      if (uVar14 < 0x38) {
        do {
          uVar8 = uVar10 & 1;
          uVar10 = (long)uVar10 >> 1;
          bVar3 = (uVar12 & 1) != 0;
          uVar12 = (ulong)(uVar8 != 0) << 0x1f | uVar12 >> 1;
          uVar14 = uVar14 - 1;
        } while (uVar14 != 0xffff);
        uVar12 = uVar12 + bVar3;
        uVar10 = uVar10 + bVar3;
      }
      else {
        uVar10 = 0;
        uVar12 = 0;
      }
    }
    uVar8 = uVar12 + uVar7;
    uVar10 = uVar10 + ((((ulong)(uVar6 & 0xff00 ^ uVar6) | 0x100) << 0x10 | uVar5 & 0xffff) >> 1) +
             (ulong)CARRY4(uVar12,uVar7);
    if (uVar9 == 0) {
      if ((uVar10 & 0x1000000) != 0) {
        bVar3 = (uVar8 & 1) != 0;
        uVar8 = ((ulong)((uVar10 & 1) != 0) << 0x1f | uVar8 >> 1) + (ulong)bVar3;
        uVar10 = (uVar10 >> 1) + (ulong)bVar3;
        bVar2 = (char)(uVar5 >> 0x18) + 1;
        uVar13 = (uint)bVar2;
        if (bVar2 == 0) goto LAB_00031a4c;
      }
    }
    else {
      if ((uVar10 == 0) && (uVar8 == 0)) {
        return 0.0;
      }
      for (; (uVar10 & 0x800000) == 0; uVar10 = uVar10 << 1 | (ulong)bVar3) {
        bVar2 = (char)uVar13 - 1;
        uVar13 = (uint)bVar2;
        if (bVar2 == 0) {
          return 0.0;
        }
        bVar3 = (long)uVar8 < 0;
        uVar8 = uVar8 << 1;
      }
    }
    uVar10 = (ulong)(uVar13 << 7) << 0x10 | uVar10 & 0xff7fffff;
  }
  return (double)CONCAT44((ulong)uVar9 << 0x10 | uVar10,uVar8);
}


// ===== dadd @ 0003198e

/* *A1 + *A0 -> D0:D1 (dsub: *A1 - *A0). Uses D0-D7. */

double dadd(double *a,double *b)

{
  long lVar1;
  long lVar2;
  byte bVar3;
  bool bVar4;
  ulong uVar5;
  uint uVar6;
  ulong uVar7;
  ulong uVar8;
  uint uVar9;
  ulong uVar10;
  uint uVar12;
  ulong uVar11;
  ulong uVar13;
  uint uVar14;
  uint uVar15;
  
  lVar1 = *(long *)a;
  if (lVar1 == 0) {
    return *b;
  }
  lVar2 = *(long *)b;
  if (lVar2 == 0) {
    return (double)CONCAT44(lVar1,*(undefined4 *)((long)a + 4));
  }
  uVar11 = *(ulong *)((long)a + 4);
  uVar13 = *(ulong *)((long)b + 4);
  uVar8 = lVar1 * 2;
  uVar9 = (uint)(lVar1 < 0) << 0xf;
  uVar10 = lVar2 * 2;
  uVar6 = (uint)(lVar2 < 0) << 0xf;
  uVar5 = uVar8;
  uVar7 = uVar11;
  uVar15 = uVar6;
  if ((uVar8 <= uVar10) && ((uVar8 != uVar10 || (uVar11 < uVar13)))) {
    uVar5 = uVar10;
    uVar7 = uVar13;
    uVar10 = uVar8;
    uVar13 = uVar11;
    uVar15 = uVar9;
    uVar9 = uVar6;
  }
  uVar6 = (uint)(uVar5 >> 0x10);
  uVar12 = (uint)(uVar10 >> 0x10);
  uVar11 = (((ulong)(uVar12 & 0xff00 ^ uVar12) | 0x100) << 0x10 | uVar10 & 0xffff) >> 1;
  uVar14 = uVar6 >> 8;
  if (uVar14 == 0xff) {
LAB_00031a4c:
    uVar11 = 0x7fffffff;
    uVar8 = 0xffffffff;
  }
  else {
    if (uVar9 != uVar15) {
      uVar11 = ~uVar11;
      uVar13 = -uVar13;
      if (uVar13 == 0) {
        uVar11 = uVar11 + 1;
      }
    }
    uVar15 = (uVar12 >> 8) - uVar14;
    if (uVar15 != 0) {
      uVar15 = ~uVar15;
      if (uVar15 < 0x38) {
        do {
          uVar8 = uVar11 & 1;
          uVar11 = (long)uVar11 >> 1;
          bVar4 = (uVar13 & 1) != 0;
          uVar13 = (ulong)(uVar8 != 0) << 0x1f | uVar13 >> 1;
          uVar15 = uVar15 - 1;
        } while (uVar15 != 0xffff);
        uVar13 = uVar13 + bVar4;
        uVar11 = uVar11 + bVar4;
      }
      else {
        uVar11 = 0;
        uVar13 = 0;
      }
    }
    uVar8 = uVar13 + uVar7;
    uVar11 = uVar11 + ((((ulong)(uVar6 & 0xff00 ^ uVar6) | 0x100) << 0x10 | uVar5 & 0xffff) >> 1) +
             (ulong)CARRY4(uVar13,uVar7);
    if (uVar9 == 0) {
      if ((uVar11 & 0x1000000) != 0) {
        bVar4 = (uVar8 & 1) != 0;
        uVar8 = ((ulong)((uVar11 & 1) != 0) << 0x1f | uVar8 >> 1) + (ulong)bVar4;
        uVar11 = (uVar11 >> 1) + (ulong)bVar4;
        bVar3 = (char)(uVar5 >> 0x18) + 1;
        uVar14 = (uint)bVar3;
        if (bVar3 == 0) goto LAB_00031a4c;
      }
    }
    else {
      if ((uVar11 == 0) && (uVar8 == 0)) {
        return 0.0;
      }
      for (; (uVar11 & 0x800000) == 0; uVar11 = uVar11 << 1 | (ulong)bVar4) {
        bVar3 = (char)uVar14 - 1;
        uVar14 = (uint)bVar3;
        if (bVar3 == 0) {
          return 0.0;
        }
        bVar4 = (long)uVar8 < 0;
        uVar8 = uVar8 << 1;
      }
    }
    uVar11 = (ulong)(uVar14 << 7) << 0x10 | uVar11 & 0xff7fffff;
  }
  return (double)CONCAT44((ulong)uVar9 << 0x10 | uVar11,uVar8);
}


// ===== ddiv @ 00031a74

/* WARNING: Removing unreachable block (ram,0x00031b0c) */
/* WARNING: Removing unreachable block (ram,0x00031b1e) */
/* *A1 / *A0 -> D0:D1. Uses D0-D7. */

double ddiv(double *divisor,double *dividend)

{
  uint uVar1;
  ulong uVar2;
  ulong uVar3;
  long lVar4;
  uint uVar6;
  ulong uVar5;
  ulong uVar7;
  ulong uVar9;
  ulong uVar8;
  ulong uVar10;
  ulong uVar11;
  ulong uVar12;
  uint uVar13;
  int iVar14;
  ulong uVar15;
  int iVar16;
  uint uVar17;
  ulong uVar18;
  int *piVar19;
  short *psVar20;
  ushort *puVar21;
  bool bVar22;
  short digitStack [2];
  ulong divisorLo;
  ushort sign;
  
  sign = (*(uint *)divisor ^ *(uint *)dividend) & 0x8000;
  uVar17 = *(uint *)dividend >> 7 & 0xff;
  uVar6 = *(uint *)divisor >> 7 & 0xff;
  puVar21 = &sign;
  if (uVar17 != 0xff) {
    if ((uVar6 == 0xff) ||
       (iVar14 = uVar17 - uVar6, uVar17 = iVar14 + 0x81,
       uVar17 == 0 || SCARRY2(iVar14,0x81) != (long)((ulong)uVar17 << 0x10) < 0)) goto LAB_00031bc6;
    puVar21 = &sign;
    if (((int)uVar17 < 0x102) && (uVar2 = *(ulong *)divisor, puVar21 = &sign, uVar2 != 0)) {
      iVar14 = 7;
      uVar8 = *(ulong *)((long)divisor + 4);
      do {
        uVar9 = uVar8;
        uVar8 = uVar9 * 2;
        uVar7 = uVar2 << 1;
        uVar2 = uVar7 | (long)uVar9 < 0;
        iVar14 = iVar14 + -1;
      } while (iVar14 != -1);
      uVar18 = uVar7 & 0xffff | (ulong)((long)uVar9 < 0);
      uVar7 = (ulong)((uint)(uVar7 >> 0x10) | 0x8000);
      uVar17 = *(uint *)dividend;
      uVar2 = *(ulong *)((long)dividend + 2);
      uVar6 = *(uint *)((long)dividend + 6);
      iVar14 = 6;
      do {
        bVar22 = (int)uVar6 < 0;
        uVar6 = uVar6 << 1;
        uVar15 = uVar2 & 0x80000000;
        uVar2 = uVar2 << 1 | (ulong)bVar22;
        uVar13 = uVar17 << 1;
        uVar1 = (uint)(uVar15 != 0);
        uVar17 = uVar13 | uVar1;
        iVar14 = iVar14 + -1;
      } while (iVar14 != -1);
      uVar17 = uVar13 & 0x7fff | uVar1 | 0x4000;
      uVar15 = (ulong)uVar6;
      psVar20 = digitStack + 1;
      digitStack[1] = 4;
      do {
        uVar5 = uVar15 * 0x10000;
        uVar6 = (uint)(uVar2 >> 0x10);
        uVar15 = CONCAT22(uVar6,uVar17) << 0x10 | (ulong)uVar6;
        uVar12 = uVar15 / uVar7 & 0xffff;
        iVar14 = 0;
        uVar2 = CONCAT22((int)(uVar15 % uVar7),(int)uVar2);
        uVar10 = uVar18 * uVar12;
        do {
          if (uVar10 <= uVar2) break;
          uVar12 = (ulong)((int)uVar12 - 1);
          uVar10 = uVar10 - uVar18;
          bVar22 = CARRY4(uVar7 * 0x10000,uVar2);
          uVar2 = uVar7 * 0x10000 + uVar2;
          iVar14 = iVar14 * 2 + (uint)bVar22;
        } while (iVar14 == 0 && uVar2 == 0);
        uVar7 = uVar7 * 0x10000;
        iVar16 = (int)uVar12;
        uVar11 = (uVar8 & 0xffff) * uVar12;
        uVar3 = (uVar2 - uVar10) - (ulong)(uVar5 < uVar11);
        uVar12 = ((uVar9 & 0x7fffffff) >> 0xf) * uVar12;
        uVar13 = (uint)uVar12;
        uVar6 = (uint)(uVar5 - uVar11 >> 0x10);
        uVar17 = (uint)(uVar11 * -0x10000 >> 0x10);
        uVar15 = CONCAT22(uVar17,uVar6 - uVar13) << 0x10 | (ulong)uVar17;
        uVar12 = uVar12 >> 0x10;
        lVar4 = uVar3 - ((uVar6 < uVar13) + uVar12);
        if ((int)(((iVar14 - (uint)(uVar2 < uVar10)) - (uint)(uVar5 < uVar11 && uVar2 - uVar10 == 0)
                  ) - (uint)(uVar3 < uVar12 || uVar6 < uVar13 && uVar3 == uVar12)) < 0) {
          iVar16 = iVar16 + -1;
          bVar22 = CARRY4(uVar8,uVar15);
          uVar15 = uVar8 + uVar15;
          uVar7 = CONCAT22((int)(uVar7 >> 0x10),(int)uVar18);
          lVar4 = uVar7 + lVar4 + (ulong)bVar22;
        }
        uVar7 = uVar7 >> 0x10;
        uVar17 = (uint)((ulong)lVar4 >> 0x10);
        uVar2 = CONCAT22((int)lVar4,(int)(uVar15 >> 0x10));
        uVar15 = uVar15 & 0xffff;
        digitStack[1] = digitStack[1] + -1;
        if (digitStack[1] == 0) goto code_r0x00031b84;
        piVar19 = psVar20 + -1;
        psVar20 = psVar20 + -1;
        *piVar19 = iVar16;
      } while( true );
    }
  }
LAB_00031bb8:
  uVar8 = 0xffffffff;
  uVar2 = CONCAT22(0xffff,*puVar21 + 0x7fff) << 0x10 | CONCAT22(0xffff,*puVar21 + 0x7fff) >> 0x10;
  goto LAB_00031bcc;
code_r0x00031b84:
  uVar8 = CONCAT22(*psVar20,iVar16);
  uVar2 = *(ulong *)(psVar20 + 1) << 0x10 | *(ulong *)(psVar20 + 1) >> 0x10;
  puVar21 = (ushort *)(psVar20 + 7);
  uVar17 = psVar20[6];
  do {
    bVar22 = (long)uVar8 < 0;
    uVar8 = uVar8 << 1;
    uVar7 = uVar2 & 0x80000000;
    uVar2 = uVar2 << 1 | (ulong)bVar22;
    if (uVar7 != 0) {
      if (uVar17 < 0x100) {
        iVar14 = 8;
        do {
          uVar6 = uVar17 & 1;
          uVar17 = uVar17 >> 1;
          uVar7 = uVar2 & 1;
          uVar9 = uVar2 >> 1;
          uVar2 = (ulong)(uVar6 != 0) << 0x1f | uVar9;
          uVar8 = (ulong)(uVar7 != 0) << 0x1f | uVar8 >> 1;
          iVar14 = iVar14 + -1;
        } while (iVar14 != -1);
        uVar2 = (ulong)(psVar20[7] | (uint)(uVar2 >> 0x10)) << 0x10 | uVar9 & 0xffff;
        goto LAB_00031bcc;
      }
      goto LAB_00031bb8;
    }
    bVar22 = SBORROW2(uVar17,1);
    uVar17 = uVar17 - 1;
  } while (uVar17 != 0 && bVar22 == (long)((ulong)uVar17 << 0x10) < 0);
LAB_00031bc6:
  uVar2 = 0;
  uVar8 = 0;
LAB_00031bcc:
  return (double)CONCAT44(uVar2,uVar8);
}


// ===== Keytbl @ 00f00000

/* XBIOS 16 Keytbl(unshift, shift, capslock): stub for the decompiler; returns the KEYTAB in D0. */

KEYTAB * Keytbl(void)

{
  KEYTAB *in_D0;
  
  return in_D0;
}


// ===== Physbase @ 00f00004

/* XBIOS 2 Physbase(): physical screen address (stub). */

void * Physbase(void)

{
  void *in_D0;
  
  return in_D0;
}


// ===== Setpalette @ 00f00008

/* XBIOS 6 Setpalette(palette): 16 colour words (stub). */

void Setpalette(short *palette)

{
  return;
}


// ===== Setcolor @ 00f0000c

/* XBIOS 7 Setcolor(colorNum, color): sets one colour, returns the old one; color -1 only reads it
   (stub). */

short Setcolor(short colorNum,short color)

{
  short in_D0w;
  
  return in_D0w;
}


// ===== Floprd @ 00f00010

/* XBIOS 8 Floprd: reads count sectors from a floppy track into buf; 0 or an error code (stub). */

short Floprd(void *buf,long filler,short dev,short sector,short track,short side,short count)

{
  short in_D0w;
  
  return in_D0w;
}


// ===== Random @ 00f00014

/* XBIOS 17 Random(): 24-bit pseudo-random number (stub). */

long Random(void)

{
  long in_D0;
  
  return in_D0;
}


// ===== Kbdvbase @ 00f00018

/* XBIOS 34 Kbdvbase(): the KBDVECS table (stub). */

KBDVECS * Kbdvbase(void)

{
  KBDVECS *in_D0;
  
  return in_D0;
}


// ===== Supexec @ 00f0001c

/* XBIOS 38 Supexec(func): calls func in supervisor mode (stub). */

long Supexec(void *func)

{
  long in_D0;
  
  return in_D0;
}


// ===== Cnecin @ 00f00120

/* GEMDOS 0x08: read a key without echo (scan code << 16 | ASCII) (stub for the decompiler) */

long Cnecin(void)

{
  long in_D0;
  
  return in_D0;
}


// ===== Cconrs @ 00f00128

/* GEMDOS 0x0A: read an edited line into buf (stub for the decompiler) */

long Cconrs(char *buf)

{
  long in_D0;
  
  return in_D0;
}


// ===== Cconis @ 00f0012c

/* GEMDOS 0x0B: -1 if a key is waiting, else 0 (stub for the decompiler) */

long Cconis(void)

{
  long in_D0;
  
  return in_D0;
}


// ===== Dsetdrv @ 00f00138

/* GEMDOS 0x0E: set the current drive; returns the drive bit map (stub for the decompiler) */

long Dsetdrv(short drive)

{
  long in_D0;
  
  return in_D0;
}


// ===== Dgetdrv @ 00f00164

/* GEMDOS 0x19: current drive (0 = A:) (stub for the decompiler) */

long Dgetdrv(void)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fsetdta @ 00f00168

/* GEMDOS 0x1A: set the disk transfer address for Fsfirst / Fsnext (stub for the decompiler) */

void Fsetdta(DTA *dta)

{
  return;
}


// ===== Super @ 00f00180

/* GEMDOS 0x20: switch to supervisor mode (stack = 0: use the user stack) / back (stub for the
   decompiler) */

long Super(void *stack)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fcreate @ 00f001f0

/* GEMDOS 0x3C: create a file; handle or negative error (stub for the decompiler) */

long Fcreate(char *name,short attr)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fopen @ 00f001f4

/* GEMDOS 0x3D: open a file (mode 0 read, 1 write, 2 both); handle or error (stub for the
   decompiler) */

long Fopen(char *name,OpenMode mode)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fclose @ 00f001f8

/* GEMDOS 0x3E: close a file (stub for the decompiler) */

long Fclose(short handle)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fread @ 00f001fc

/* GEMDOS 0x3F: read count bytes; bytes read or error (stub for the decompiler) */

long Fread(short handle,long count,void *buf)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fwrite @ 00f00200

/* GEMDOS 0x40: write count bytes; bytes written or error (stub for the decompiler) */

long Fwrite(short handle,long count,void *buf)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fdelete @ 00f00204

/* GEMDOS 0x41: delete a file (stub for the decompiler) */

long Fdelete(char *name)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fseek @ 00f00208

/* GEMDOS 0x42: seek (mode 0 start, 1 current, 2 end); new position (stub for the decompiler) */

long Fseek(long offset,short handle,SeekMode mode)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fdup @ 00f00214

/* GEMDOS 0x45: duplicate a standard handle (stub for the decompiler) */

long Fdup(short handle)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fforce @ 00f00218

/* GEMDOS 0x46: redirect standard handle std to handle (stub for the decompiler) */

long Fforce(short std,short handle)

{
  long in_D0;
  
  return in_D0;
}


// ===== Dgetpath @ 00f0021c

/* GEMDOS 0x47: current directory of drive (0 = current) into buf (stub for the decompiler) */

long Dgetpath(char *buf,short drive)

{
  long in_D0;
  
  return in_D0;
}


// ===== Malloc @ 00f00220

/* GEMDOS 0x48: allocate size bytes (-1: largest free block) (stub for the decompiler) */

void * Malloc(long size)

{
  void *in_D0;
  
  return in_D0;
}


// ===== Mfree @ 00f00224

/* GEMDOS 0x49: free a Malloc block (stub for the decompiler) */

long Mfree(void *block)

{
  long in_D0;
  
  return in_D0;
}


// ===== Mshrink @ 00f00228

/* GEMDOS 0x4A: shrink a block (first word 0) (stub for the decompiler) */

long Mshrink(short zero,void *block,long size)

{
  long in_D0;
  
  return in_D0;
}


// ===== Pterm @ 00f00230

/* GEMDOS 0x4C: terminate with code (does not return) (stub for the decompiler) */

void Pterm(short code)

{
  return;
}


// ===== Fsfirst @ 00f00238

/* GEMDOS 0x4E: first file matching spec into the DTA; 0 or error (stub for the decompiler) */

long Fsfirst(char *spec,short attr)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fsnext @ 00f0023c

/* GEMDOS 0x4F: next matching file; 0 or error (stub for the decompiler) */

long Fsnext(void)

{
  long in_D0;
  
  return in_D0;
}


// ===== Bconout @ 00f0030c

/* BIOS 3: write character c to device dev (2 = console) (stub for the decompiler) */

long Bconout(short dev,short c)

{
  long in_D0;
  
  return in_D0;
}


// ===== Setexc @ 00f00314

/* BIOS 5: set exception vector vec (0x101 etv_critic ...) to handler, -1 only reads; returns the
   old one (stub for the decompiler) */

void * Setexc(short vec,void *handler)

{
  void *in_D0;
  
  return in_D0;
}


