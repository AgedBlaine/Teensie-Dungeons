{
    using namespace padUI;
    auto original=game;
    auto oldEditing=editing;
    auto oldTime=now;
    auto oldPads=dev;
    int connected=0;
    for(int j=0;j<=GLFW_JOYSTICK_LAST;j++)connected+=glfwJoystickPresent(j) && glfwJoystickIsGamepad(j);
    log<<"Mapped hardware controllers present: "<<connected<<endl;
    check(sonyName("Sony DualSense") && sonyName("Wireless Controller") && !sonyName("Xbox Wireless Controller"),"controller family detection");
    for(int i=0;i<5;i++)dev[i].online=true;
    dev[2].sony=dev[4].sony=true;
    Samples inputs{};
    auto tick=[&]{
        press=release=rightPress=false;now+=.016f;
        dispatch(inputs,false,false,false);
    };
    auto tapPad=[&](int id,Key key){
        inputs[id].buttons[key]=1;tick();
    };
    auto lift=[&]{inputs={};tick();};
    stops={{350,413},{350,490},{350,567}};
    tapPad(1,Down);
    check(active==1 && mouse.y==490,"D-pad snaps to local multiplayer");
    lift();stops.clear();
    beginUI();tapPad(1,Accept);::menu();endUI();
    require(view==LocalJoin && joined==VI{1},"pad opens local menu");
    lift();
    beginUI();
    for(int i=2;i<=4;i++)inputs[i].buttons[Accept]=1;
    tick();::menu();endUI();
    check(joined==VI{1,2,3,4},"four controllers join without duplicate seats");
    TakeScreenshot("local-join.png");
    lift();beginUI();tapPad(2,MenuKey);::menu();endUI();lift();
    check(lobby->couch==4 && lobby->assignment==array<int,4>{0,1,2,3} && seatFor(0)==3,"four local players and shared keyboard fallback");
    beginUI();choose();endUI();TakeScreenshot("local-heroes.png");
    beginUI();help();endUI();TakeScreenshot("pad-controls.png");
    active=2;
    beginUI();help();endUI();TakeScreenshot("ps-controls.png");
    dev[2].pos={889,145};beginUI();tapPad(2,Accept);choose();endUI();lift();
    check(editing==2 && lobby->mine(2) && !lobby->mine(3),"second controller selects its own hero");
    lobby->assign(1,2);lobby->assign(0,2);
    check(lobby->mine(0) && lobby->mine(1) && lobby->mine(2),"local seat reassignment");
    lobby->start();
    require(view==Play && game.phase==Path,"local party starts");
    check(lobby->action({Vote,0,2}) && !lobby->action({PickPath,0,2}),"local route voting");
    game.phase=Camp;
    for(int s=0;s<4;s++){
        lobby->activeSeat=s;
        require(!lobby->allRested() && lobby->action({RestVote,-1,s}),"local rest vote");
    }
    check(lobby->allRested(),"all four local players vote to rest");
    game.phase=Forge;
    for(int s=0;s<4;s++){
        lobby->activeSeat=s;
        require(!lobby->forgeReady() && lobby->action({Engrave,-1,s}),"local forge choice");
    }
    check(lobby->forgeReady(),"all four local forge choices");
    game=fight;game.actor=3;combatLock=true;tick();
    tapPad(2,Accept);
    check(!press && lobby->seat()==3,"spectator cannot activate combat actions");
    lift();game.actor=2;tick();
    require(lobby->seat()==2 && active==2,"turn changes active pad");
    tapPad(2,Accept);require(press,"primary down");
    inputs[1].buttons[Accept]=1;inputs[2].axes[0]=1;tick();
    require(!press && active==2,"held input owns drag");
    lift();check(release && !press,"controller drag releases once");
    tick();require(!release,"no duplicate releases");
    tapPad(2,Rotate);check(padUI::rotate && dev[2].ps(),"square rotates gear");lift();
    tapPad(2,Pack);check(padUI::pack,"triangle backpack shortcut");lift();
    dev[2].online=false;tick();
    check(active==0 && lobby->seat()==2,"keyboard takes disconnected combat turn");
    combatLock=false;dev[2].online=true;
    joined={0,2};lobby->localGame(2);
    check(lobby->assignment==array<int,4>{2,3,2,3} && seatFor(0)==3 && seatFor(2)==2 && !allowed(1),"keyboard plus one controller split party");
    lobby->leave();
    view=Join;active=1;roomDigits.clear();
    for(int i=0;i<3;i++){
        beginUI();mouse={516.f+102*i,384};press=true;::menu();endUI();
    }
    check(roomDigits=="123","controller-accessible Steam ID keypad");
    roomDigits.clear();view=Home;
    game=original;editing=oldEditing;now=oldTime;
    dev=oldPads;joined.clear();active=0;stops.clear();press=release=rightPress=false;
    back=padUI::rotate=padUI::pack=padUI::menu=fullscreen=editor=false;
}
