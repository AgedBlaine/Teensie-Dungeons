#pragma once
void testReplay(function<void(bool,string)> check){
    // Run the co-op simulation against the actual shipped multiplayer rules.
    dataSet=releaseCatalog;
    checkCatalog();
    auto before=catalogVersion();
    // Relay the same packets as Steam between two independent lobby objects and game states.
    Lobby host, client;
    host.host = host.self = client.host = 13;
    client.self = 27;
    host.id = client.id = 100;
    host.members[3] = 13;
    host.version = client.version = before;
    Packet up{}, down{};
    host.testSend = [&](const Packet &p) {
        down = p;
        return true;
    };
    client.testSend = [&](const Packet &p) {
        up = p;
        return true;
    };
    game = Game{};
    client.send(Packet{.type = Hello});
    host.receive(up, 27);
    client.receive(down, 13);
    check(client.seat() == 2 && !host.controls(3, 27) && host.controls(1, 13) &&
              !host.authorized({PickPath, 1}, 27) && host.authorized({Sell, 7, 3}, 27),
          "seat and host authorization");
    check(host.authorized({Give,0,2,3},27) && host.authorized({Give,0,3,2},27) &&
          host.authorized({Give,0,4,3},27) && host.authorized({Give,0,4,2},27),"transfer ownership");
    game.phase=Camp;
    check(!host.authorized({Next},13) && host.authorized({RestVote,-1,2},27) &&
          !host.authorized({RestVote,-1,3},27),"rest vote ownership");
    game.act({RestVote,-1,2});
    require(!host.allRested(),"host has not voted");
    game.act({RestVote,-1,3});
    check(host.allRested() && host.authorized({Next},13),"rest needs all connected players");
    game.phase=Draft;
    host.assign(1,2);
    check(host.controls(1,27) && host.controls(2,27),"guest assigned two heroes");
    host.assign(1,3);
    client.preview(2);
    check(up.type==PreviewKit,"live kit preview sent");
    game.u[2].kit.animal=-1;
    host.receive(up,27);
    check(game.u[2].kit.ok(),"live kit preview received before ready");
    client.submit(true);
    host.receive(up, 27);
    host.start();
    auto server = game;
    game = Game{};
    client.receive(down, 13);
    check(view == Play && game.paths == server.paths && game.rng == server.rng,
          "handshake, ready and seeded launch");
    client.action({Vote, 0, 2});
    swap(game, server);
    host.receive(up, 27);
    host.receive(up, 27);
    swap(game, server);
    client.receive(down, 13);
    check(host.revision == 1 && client.revision == 1 && game.votes[2] == 0 && server.votes == game.votes,
          "host validation, stale packet rejection and replication");
    for (int pass = 0; pass < 80; pass++) {
        Cmd cmd{server.awaitingRoll ? RollTurn : server.phase == Path     ? PickPath
                : server.phase == Battle ? End
                : server.phase == Enemy  ? EnemyTick
                                         : Next,
                0};
        if (server.phase == Lost) break;
        if(server.phase==Camp) {
            server.resting[2]=server.resting[3]=game.resting[2]=game.resting[3]=true;
        }
        if (!server.awaitingRoll && server.phase == Battle && server.actor == 2) {
            require(client.action(cmd), "guest action");
            swap(game, server);
            host.receive(up, 27);
            swap(game, server);
        } else {
            swap(game, server);
            require(host.action(cmd), "host action");
            swap(game, server);
        }
        client.receive(down, 13);
        require(game.phase == server.phase && game.rng == server.rng && game.dice == server.dice &&
                    game.actor == server.actor && game.u[3].funds() == server.u[3].funds(),
                "replication mismatch");
    }
    check(client.revision == host.revision && client.revision > 5,
          "independent co-op replay through " + str(client.revision) + " commits");
    {
        game=Game{};
        game.begin(811);
        game.paths={3,3,5};
        require(game.act({PickPath,forgeRoute}),"enter multiplayer forge");
        server=game;
        require(client.action({Engrave,game.innates(2).front(),2,2}),"guest engraving request");
        swap(game,server);
        require(host.action({Engrave,game.innates(3).front(),3,3}),"host engraving");
        auto hostChoice=down;
        host.receive(up,27);
        auto guestChoice=down;
        int accepted=host.revision;
        host.receive(up,27);
        check(host.forgeReady() && accepted==host.revision && !host.action({Engrave,-1,3}),
              "concurrent forge submissions commit once per player");
        swap(game,server);
        client.receive(hostChoice,13);
        client.receive(guestChoice,13);
        check(client.forgeReady() && client.revision==accepted && game.runes==server.runes,
              "both rune choices replay identically");
    }
    host.id = client.id = 0;
    dataSet=defaults;
}
