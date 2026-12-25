// Exercise every class item through the same command, hit and turn paths as play.
void testClassGear(function<void(bool,string)> check,Game base){
    auto fight=base;
    for(auto &h:base.u){
        h.bag.clear(); h.hp=h.maximum=40;h.armor=h.ward=0;
    }
    base.nativeDice=3;
    base.hero().kit.skills={0,1};
    auto equip=[](Unit &unit,int id){ unit.bag.push_back(unit.fit(id).value()); };
    auto item=[&](int id){
        Game g=base;
        equip(g.hero(),id);
        return g;
    };
    auto cast=[](Game &g,int key,int id,VI row){
        for(int j=0;j<row.size();j++) require(g.act({Slot,row[j],key,j}),"Equipment slot "+str(key));
        require(g.act({Cast,id}),"Equipment cast "+str(key));
    };
    auto apply=[](Game &g,int id,string kind,int n){
        g.apply(J::array({J{{"Kind",kind},{"Target","Target"},{"Amount",n}}}),id);
    };
    for(int id=0;id<20;++id){
        if(id==9 || id==11 || id==12)continue;
        Kit kit;kit.choose(id);kit.items[1]=27+id;
        require(kit.ok(),"Missing class item "+str(id));
    }
    check(true,"retained original signature gear options");
    {
        auto use=[](Game &g,int id,int to=-1){return g.act({Use,id,g.actor,to});};
        auto g=item(59);
        check(!use(g,59,1) && use(g,59,4) && g.u[4].status[7]==3 && !g.u[5].status[7] &&
              g.hero().item(59)<0,"Combustion burns one enemy and consumes the scroll");
        g=item(60);
        g.u[2].locks[0]={0,5,4};
        check(!use(g,60,4) && !use(g,60,1) && use(g,60,2) && g.u[2].locks.at(0)==VI{0,0,4},
              "Salvation releases exactly one ally lock");
        g=item(61);g.u[1].hp=12;
        check(!use(g,61,4) && use(g,61,1) && g.u[1].hp==18,"Rejuvenation restores six ally HP");
        g=item(62);
        check(use(g,62,5) && g.u[5].status[1]==4 && !g.u[4].status[1],"Freezing applies Chilly 4 to one foe");
        g=item(63);g.u[1].extra=0;
        check(use(g,63,1) && g.u[1].extra==1,"Timewalk grants an ally one reroll");
        g=item(63);int old=g.rerolls;
        check(use(g,63,g.actor) && g.rerolls==old+1,"Timewalk grants an immediate self reroll");
        g=item(64);
        check(use(g,64) && all_of(g.foes.begin(),g.foes.end(),[&](int id){return g.u[id].status[2]==3;}) &&
              !g.hero().status[2],"Infection poisons every enemy");
        g=item(65);
        g.loans={{4,2,0,-1}};g.dice={3,0,5,4};g.slots[1]={2,-1};
        check(use(g,65) && g.dice==VI{3,0,5,4,6} && g.goldenDie(4) && g.borrowed(3) &&
              !g.borrowed(4) && g.assigned(2),"Quickening adds a golden six without moving loans or slots");
        auto next=g;
        next.queue={3};next.nextTurn();next.rollTurn();
        check(!next.traits.goldenSixes && next.dice.size()==cls(0)["Dice"].get<int>(),
              "Quickening expires at turn end");
        equip(g.hero(),66);
        check(use(g,66) && g.hero().funds()==12 && g.dice==VI(5,0) && g.slots.empty(),
              "Midas spends all four remaining dice including slotted, golden and borrowed dice");
        equip(g.hero(),66);
        require(!use(g,66) && g.hero().item(66)>=0,"Midas requires an unspent die");
        g=item(67);g.hero().armor=2;
        require(use(g,67),"Stoneskin drink");
        g.queue={3};g.nextTurn();
        check(g.hero().armor==7,"Stoneskin grants five Armor that persists across turns");
        g=item(68);g.hero().status={0,4,9,6,1,2,3,7};
        check(use(g,68) && g.hero().status==VI{0,0,3,0,0,2,0,1,0,0,0},"Elixer purges six from self");
    }
    {
        auto duel=item(6);
        auto &enemy=duel.u[4];
        enemy.armor=9;
        enemy.grantWard(4,3);
        enemy.addStatus(statusId("Quills"),1);
        require(duel.frontmost(duel.actor) && duel.front(itemBase+6)==0,"Sword replaces old frontline bonus");
        auto slash=[&]{
            auto &t=gear(6)["Skill"];
            duel.apply(t["Effects"],4,2,0,itemBase+6,-1,&t);
        };
        slash();
        check(enemy.hp==38 && enemy.defense()==12 && duel.hero().hp==39,
              "Knight's Sword bypasses Armor and Ward without an extra Quills hit");
        swap(duel.party[0],duel.party[1]);
        slash();
        check(enemy.hp==38,"Knight's Sword is inactive even one rank behind the front");
        duel.u[duel.party[0]].hp=0;
        duel.apply(J::array({{{"Kind","Multi Hit"},{"Target","Target"},{"Hits",3},{"Amount",1}}}),4,0,0,0);
        check(enemy.hp==36,"Knight's Sword follows the living front rank once per target per technique");
    }
    auto g=item(24);
    g.hero().status.assign(conditions.size(),0);
    g.hero().locks.clear();
    g.roll();
    check(g.dice.size()==cls(g.hero().kit.animal).value("Dice",4)+1 && g.dice.front()==1 && !g.hero().sum("Armor"),"Pearl adds one die showing 1 without armor");
    g=item(10);
    g.hero().status.assign(conditions.size(),0);
    g.hero().locks.clear();
    g.hero().incoming.clear();
    g.hero().gifted.clear();
    int normalDice=cls(g.hero().kit.animal).value("Dice",4);
    g.round=1;
    g.roll();
    check(g.nativeDice==normalDice+1 && g.empoweredCount==1 && !g.giftedRoll && !g.hero().status[5],
          "Potential adds one golden opening die without applying Empower");
    g.roll(true);
    require(g.nativeDice==normalDice+1 && g.empoweredCount==1,"Potential reroll keeps one golden die");
    g.round=2;
    g.roll();
    check(g.nativeDice==normalDice && !g.empoweredCount,"Potential expires after the first turn");
    g.round=1;
    g.hero().status[5]=2;
    g.hero().gifted.resize(conditions.size());g.hero().gifted[5]=1;
    g.roll();
    check(g.nativeDice==normalDice+3 && g.empoweredCount==3 && g.giftedRoll==1,
          "Potential returns next battle and stacks with Empower");
    g=item(58);
    g.hero().kit.choose(6);
    cast(g,30,4,{1});
    check(g.hero().ward==1 && g.u[4].hp==36,"Mirage Gauntlet grants one Ward across both hits");
    cast(g,31,4,{0});
    check(g.hero().ward==1,"Mirage Gauntlet only triggers on Flurry of Blows");
    swapTechniques(skill(15),15);
    g=item(58);
    g.hero().kit.choose(6);
    cast(g,31,4,{1});
    check(g.hero().ward==1,"Mirage Gauntlet follows swapped Flurry of Blows");
    swapTechniques(skill(15),15);
    g=item(27);
    cast(g,itemBase+27,2,{0});
    check(all_of(g.party.begin(),g.party.end(),[&](int i){return g.u[i].ward==1;}),"Pennant gives party Ward");
    g=item(28);g.hero().damage(20);require(!g.hero().relics.rage,"half HP boundary");
    g.hero().damage(1);g.roll();g.roll(true);
    check(g.rageIndex==0 && g.nativeDice==cls(0)["Dice"].get<int>()+1,"Rage survives rerolls");
    g.battle(false);check(!g.u[3].relics.rage,"Rage resets each battle");
    g=item(29);g.hero().armor=4;g.hero().damage(3);g.hero().damage(4);
    g.hero().kit.skills={7,8};
    g.apply(J::array({J{{"Kind","Damage"},{"Target","Target"},{"Amount",3}}}),4,0,0,14);
    check(g.u[4].hp==35 && !g.hero().charges("Armor block"),"Prism stores one spell charge");
    {
        auto x=item(29);auto &w=x.hero();w.kit.skills={7,8};w.armor=4;w.grantWard(3,3);
        w.damage(3);w.cover=4;w.damage(4);
        auto spellHit=[&]{x.apply(J::array({J{{"Kind","Multi Hit"},{"Target","Target"},{"Amount",2},{"Hits",2}}}),4,0,0,14);};
        spellHit();check(x.u[4].hp==36,"Cover or Ward alone cannot charge Prism");
        w.damage(4);w.damage(4);spellHit();spellHit();
        check(x.u[4].hp==26,"Prism caps at one charge and buffs only one spell hit");
        x=item(31);x.u[4].armor=x.u[5].armor=20;
        x.apply(J::array({J{{"Kind","Multi Hit"},{"Target","Enemies"},{"Amount",2},{"Hits",2}}}),4);
        apply(x,4,"Damage",4);
        check(x.u[4].hp==36 && x.u[5].hp==36,"Opening Pierce covers the whole first technique only");
        x=item(35);auto form=[&](int id){x.apply(J::array({J{{"Kind","Summon"},{"Creature",id},{"Target","Self"}}}),3);};
        form(5);x.hero().revert();form(7);check(x.rerolls==0,"First form is shared across Garland bonuses");
        x=item(28);x.hero().damage(40);check(!x.hero().relics.rage,"Lethal hits do not activate Rage");
    }
    g=item(30);auto normal=base;
    normal.queue.clear();g.queue.clear();normal.nextTurn();g.nextTurn();
    check(g.u[3].init==normal.u[3].init+3,"Quickness adds three to initiative");
    g=item(31);g.u[4].armor=9;apply(g,4,"Damage",4);apply(g,4,"Damage",4);
    check(g.u[4].hp==36,"Opening Pierce only once");
    g=item(32);g.party={2,3,1,0};g.u[4].armor=3;
    apply(g,3,"Advance",1);apply(g,4,"Damage",3);apply(g,4,"Damage",3);
    check(g.u[4].armor==1 && g.u[4].hp==36,"Vaulting Spurs before next hit");
    g=item(33);bool found=false;
    for(int i=1;i<=100 && !found;++i){
        auto a=base;a.rng.seed(i);a.roll();
        if(any_of(a.dice.begin(),a.dice.end(),[](int v){return !(v%2);})) continue;
        g.rng.seed(i);g.roll();a.roll(true);
        found=g.dice==a.dice && g.seeds==a.seeds && g.rerolls==0;
    }
    check(found,"Stillwater automatically rerolls odd pools once");
    g=item(34);g.hero().kit.skills={5,8};g.dice={4,4,6};
    cast(g,10,4,{0,1});check(g.dice==VI{1,0,6},"Charts return one spent double");
    for(int pet:{5,6,7}){
        g=item(35);
        g.apply(J::array({J{{"Kind","Summon"},{"Creature",pet},{"Target","Self"}}}),3);
        check(g.hero().relics.uses.count("Transform") && (pet==5?g.hero().ward==2:pet==6?g.hero().armor==3:g.rerolls==1),
              "Garland form "+str(pet));
    }
    g=item(36);g.hero().kit.skills={2,1};g.u[2].locks[5]={5};g.u[2].status[0]=6;
    cast(g,5,2,{0});
    check(!g.u[2].status[0] && g.u[2].locks.empty(),"Bell purges six on unlock");
    g=base;equip(g.u[2],37);g.hero().incoming.push_back({5,2,10,-1});g.roll();
    cast(g,2,4,{g.nativeDice});
    check(g.hero().ward==2 && g.u[2].relics.uses.at("Ally spends loan/Ward")==g.round,"Encore rewards using a shared die");
    g=item(38);g.hero().kit.skills={22,1};g.dice[0]=6;cast(g,45,2,{0});
    check(all_of(g.foes.begin(),g.foes.end(),[&](int id){return g.u[id].status[7]==2;}),"Cinder burns all enemies");
    g=item(39);g.hero().kit.skills={29,1};g.u[4].armor=1;
    cast(g,2,4,{1});cast(g,58,4,{0});
    check(g.dice==VI{0,2,5},"Hammer restores the lowest spent die");
    g=item(40);g.u[4].hp=1;g.u[4].status[2]=4;g.u[4].finish(g.rng);g.result();g.result();
    check(g.u[5].status[2]+g.u[6].status[2]==2,"Spores transfer once to a survivor");
    g=item(41);apply(g,2,"Swap",1);apply(g,1,"Swap",1);
    check(g.hero().ward==1 && g.u[2].ward==1 && !g.u[1].ward,"Ribbon first swap only");
    g=item(42);g.hero().kit.skills={24,11};g.u[4].armor=20;
    cast(g,48,4,{0});cast(g,23,4,{2});cast(g,2*11,4,{1});
    check(!g.hero().charges("Health cost") && g.u[4].hp==37,"Chalice converts two costs into piercing damage");
    g=item(42);g.u[4].armor=20;g.u[4].addStatus(statusId("Quills"),1);
    for(int i=0;i<4;i++)g.gainCharge(3,"Health cost");
    g.apply(J::array({J{{"Kind","Multi Hit"},{"Target","Target"},{"Amount",1},{"Hits",3}}}),4);
    check(g.u[4].hp==34 && g.hero().hp==35 && !g.hero().charges("Health cost"),
          "Chalice spends on consecutive hits and each separate hit triggers Quills");
    g=item(43);g.u[4].armor=3;g.u[4].ward=1;apply(g,4,"Push",1);apply(g,4,"Pull",1);
    check(g.u[4].armor==1 && g.u[4].ward==1,"Crosswind breaks Armor on both directions");
    g=item(44);equip(g.u[2],2);g.phase=Camp;g.u[2].hp=5;
    require(g.act({CampUse,2,2,2}),"camp potion");
    g.phase=Battle;equip(g.hero(),2);g.hero().hp=5;require(g.act({Use,2}),"combat potion");
    g.shop();check(g.hero().bag.at(g.hero().item(47)).stored==2 && g.act({Sell,47,3}) &&
           g.hero().funds()==1 && g.hero().bag.at(g.hero().item(47)).stored==1,"Flask Saver stacks, sells one for one gold");
    g=item(44);g.phase=Camp;
    for(int i=0;i<7;++i) g.hero().bag.push_back({coinBase+i,1+i%2,i/2,0,1});
    // A 1x2 holster and seven coins occupy all nine cells.
    g.hero().bag.back()={coinBase+6,0,2,0,1};
    equip(g.u[2],2);g.u[2].hp=2;
    require(g.act({CampUse,2,2,2}),"full-pack potion");
    check(g.hero().pendingFlasks==1 && g.act({Give,coinBase+6,3,2,0,0,0,1}) &&
          g.hero().item(47)>=0 && g.hero().pendingFlasks==0,"Flask Saver holds empties until space opens");
    g=item(45);g.u[2].owner=3;g.u[2].pet=3;g.u[2].cover=5;
    apply(g,2,"Damage",6);
    check(g.u[2].ward==2 && g.u[2].hp==39,"Lantern protects the summon beneficiary");
    g=item(46);g.shop();g.stock={7};auto cost=g.shopCost(gear(7)["Price"]);
    check(g.shopCost(2)==1 && !g.act({Buy,7,2}) && g.firstPurchase && g.u[2].money(cost) &&
          g.act({Buy,7,2}) && !g.u[2].funds() && g.shopCost(5)==5,"Velvet discounts one completed party purchase");
    g.shop();check(g.shopCost(5)==2,"Velvet resets at a new merchant");
    for(int i=0;i<5;++i){
        auto g=fight;
        auto &h=g.hero();
        h.kit.choose(20+i);h.kit.items[1]=48+i;
        require(h.kit.ok(),"recruit gear choice");
        h.bag.clear();h.bag.push_back(h.fit(48+i).value());
        g.nativeDice=3;g.foes={4,5,6};
        for(int j:g.foes){g.u[j].hp=g.u[j].maximum=30;g.u[j].armor=0;}
        auto cast=[&](int k,int d,int target){
            require(g.act({Slot,d,k,0}) && g.act({Cast,target}),"recruit gear cast "+str(k));
        };
        if(i==0){
            cast(72,1,1);
            g.apply(skill(36)["First"]["Effects"],2);
            require(g.u[4].hp+g.u[5].hp+g.u[6].hp==88,"one immediate attack");
            g.rollTurn();
            require(g.u[4].hp+g.u[5].hp+g.u[6].hp==84,"both turrets act normally");
        }else if(i==1){
            cast(75,0,4);
            require(g.dice==VI{0,6,6} && h.locks[75]==VI{3},"turn only loose dice");
        }else if(i==2){
            cast(77,1,1);
            g.apply(skill(38)["Second"]["Effects"],2);
            require(h.power(StatusOp::Retaliate)==2 && g.u[1].power(StatusOp::Retaliate)==2 && !g.u[2].power(StatusOp::Retaliate),"briar once");
        }else if(i==3){
            h.kit.skills[1]=8;g.dice={5,5,1};
            g.u[1].hp=1;g.u[1].cover=2;g.u[2].hp=2;
            require(g.act({Slot,0,17,0}) && g.act({Slot,1,17,1}) && g.act({Cast,4}) &&
                g.u[2].cover==4 && petDef(g.u[2].pet).value("Decoy",false) && g.u[1].cover==2,"inkpot");
        }else{
            cast(80,0,6);
            g.apply(skill(40)["First"]["Effects"],5);
            require(h.funds()==2,"first pull only");
        }
        check(true,txt(gear(48+i),"name")+" passive");
    }
}
