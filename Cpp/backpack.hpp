#pragma once
void pack(bool shop) {
    auto &h = game.u[packSeat];
    int n = h.size();
    float cell = 360.f / n;
    float x = shop ? 956 : 390, y = shop ? 280 : 288;
    if (!shop) {
        popup(h.name() + "’s backpack", 760, 555, false);
        if (button({1035, 193, 41, 40}, "×") || mark({1035, 193, 41, 40})) {
            resetInput();
            return;
        }
    }
    for(int j=0;j<n*n;j++)padUI::focus({x+j%n*cell,y+j/n*cell,cell,cell});
    for (int j = 0; j < n * n; j++)
        box({x + j % n * cell, y + j / n * cell, cell - 1, cell - 1}, rgb(0x181322), rgb(0x48394e), 9);
    if(!shop) for(int i=0;i<4;++i){
        auto b=center(455+i*177,132,170,59);
        box(b,rgb(0x322940),i==packSeat?gold:ink,12);
        portrait(game.u[i].kit.animal,b.x+26,132,47);
        text(game.u[i].name(),b.cx()+21,132,17,cream,110);
        if(i!=packSeat && (click(b) || (release && over(b) && (moving>=0||pile>=0)))){
            int id=pile>=0?pile:moving;
            if(id>=0){
                auto &dst=game.u[i];auto slot=dst.fit(id);
                if(coin(id)){
                    slot=dst.fit(dst.newPile());
                    for(auto q:dst.bag)if(coin(q.id)&&q.stored+coinsHeld<=goldStackLimit())slot=q;
                }
                if(slot)send({Give,id,packSeat,i,slot->x,slot->y,slot->r,coinsHeld});
                else toast("No room in that pack");
            }else packSeat=i;
            picked=moving=pile=-1;return;
        }
    }
    if(moving>=0 && h.item(moving)<0)moving=-1;
    if (h.item(picked) < 0)
        picked = h.bag.empty() ? -1 : h.bag[0].id;
    if(pile>=0 && h.item(pile)<0) pile=-1;
    if(rightPress) pile=-1;
    if(!studio && !shop && over({x,y,360,360})) {
        int col=int((mouse.x-x)/cell), row=int((mouse.y-y)/cell), at=-1;
        for(auto a:h.bag) if(coin(a.id)&&a.x==col&&a.y==row) at=a.id;
        if(press && (pile>=0 || at>=0)) {
            press=false;
            if(pile>=0 && pile!=at) {
                send({Give,pile,packSeat,packSeat,col,row,0,coinsHeld});
                pile=-1;
            } else {
                picked=at;
                sound(fx::liftGold);
                coinsHeld=pile==at?min(coinsHeld+1,h.bag[h.item(at)].stored):1;
                pile=at; coinAt=now;coinDown=true;origin=mouse;
            }
        }
    }
    if(pile>=0 && coinDown) {
        bool dragged=abs(mouse.x-origin.x)+abs(mouse.y-origin.y)>8;
        if(dragged||now-coinAt>.28f) coinsHeld=h.bag[h.item(pile)].stored;
        if(release) {
            coinDown=false;
            if(dragged && over({x,y,360,360})) {
                send({Give,pile,packSeat,packSeat,int((mouse.x-x)/cell),int((mouse.y-y)/cell),0,coinsHeld});
                pile=-1;
            }
        }
    }
    if(rightPress)moving=-1;
    bool rotate = padUI::rotate && !studio && !blockMark;
    auto draw = [&](Piece p, bool ghost) {
        R r = p.worn() ? shop ? center(906, 318, 69, 69) : center(425, 239, 65, 65)
                       : R{x + p.x * cell + 2, y + p.y * cell + 2, p.w() * cell - 4, p.h() * cell - 4};
        if (!ghost && moving<0 && (click(r,false) || mark(r))) {
            picked = p.id;
            if (!p.worn() && !studio) {
                moving = p.id;
                rotation = p.r;
                origin = mouse;
            }
        }
        box(r, ghost ? h.fits(p) ? rgb(0x456654) : rgb(0x963742) : rgb(0x514559),
            p.id == picked ? gold : rgb(0x957463), 11);
        float t = clamp((now - slideAt) / .22f, 0.f, 1.f), a = clamp((now - spinAt) / .2f, 0.f, 1.f);
        float b = p.id == lastMoved ? sinf(t * 2 * PI) * (1 - t) : 0;
        inventoryArt(p,r,(p.r - (p.id == lastMoved ? powf(1 - a, 3) : 0)) * PI / 2,b);
        if(coin(p.id) || gear(p.id).value("EmptyFlask",false)) text(str(p.stored),r.cx(),r.cy()+15,22,cream,45,true);
        if (p.worn())
            text("Worn", r.cx(), r.y + r.h + 12, 15, mint);
    };
    for (auto p : h.bag)
        if (p.id != moving)
            draw(p, false);
    if (picked < 0) {
        text("Empty pack", shop ? 1136 : 916, shop ? 715 : 458);
        return;
    }
    Piece p = h.bag[h.item(picked)];
    auto &g = gear(p.id);
    int stored = p.stored;
    if(coin(p.id)){
        icon(9,915,354,104);
        text(str(p.stored)+" gold",915,440,25,gold);
        text("Click to count, hold for all",915,484,18);
        text(padUI::active?"Press right stick to cancel":"Right-click to cancel",915,511,17,peach);
        if(pile>=0){
            icon(9,mouse.x,mouse.y,48);
            text(str(coinsHeld),mouse.x,mouse.y+12,20,cream,42,true);
        }
        return;
    }
    if (shop) {
        text(txt(g, "name"), 1136, 671, 23, gold);
        prop(center(1136, 671, 240, 26), g, "name");
        string detail = g.value("Bank", false) ? str(stored) + " gold inside • Selling forfeits savings"
                        : g["Skill"].is_null() ? desc(g)
                                               : info(g["Skill"]);
        if(!g["Skill"].is_null()) techniqueText(g["Skill"],1136,699,470,false);
        else text(detail, 1136, 705, 18, cream, 470);
        if (g.value("Bank", false)) {
            if (button(center(1031, 764, 183, 53), "Break +" + str(stored) + " gold", true, true, 19))
                send({BreakBank, p.id, packSeat});
        } else if (p.worn())
            text("Worn • 0 cells", 1031, 764, 18, mint);
        else
            rotate |= button(center(1031, 764, 183, 53), "Rotate  (R)",false,true,22,false);
        if (button(center(1241, 764, 202, 53), "Sell  •  " + str(salePrice(g.value("Price",0))) + " gold"))
            send({Sell, p.id, packSeat});
        text("Select an item in the grid to sell it.", 1136, 814, 16, peach);
    } else {
        icon(g["art"], 915, 349, 111);
        footprint(g, 1041, 296);
        text(txt(g, "name"), 915, 429, 24, gold, 280);
        prop(center(915, 429, 270, 27), g, "name");
        if (g["Skill"].is_null()) {
            gearText(desc(g), 915, 483, 19, cream, 294);
            prop(center(915, 469, 292, 26), g, "desc");
        } else {
            auto &t = g["Skill"];
            if (studio) useMarker(t, 1036, 447);
            need(t, 813, 478, 35);
            text(txt(t), 951, 469, 20, cream, 194);
            techniqueText(t,942,493,180,false);
            editTech(t, center(951, 469, 190, 24), center(942, 493, 178, 21));
        }
        if (studio) {
            if(coin(p.id)) return;
            gearButton(g, 915, 588);
            int j = 0;
            for (string key : {"Price"}) {
                R r = center(814 + j % 3 * 103, 542 + j / 3 * 38, 100, 31);
                text(key + " " + str(g[key]), r.cx(), r.cy(), 16, gold, 98);
                prop(r, g, key);
                j++;
            }
        } else {
            if (!p.worn())
                rotate |= button({798, 531, 234, 51}, padUI::active?"Rotate":"Rotate   (R)",false,true,22,false);
            if (g.value("Bank", false) &&
                button({798, 592, 234, 51}, "Break   +" + str(stored) + " gold", true))
                send({BreakBank, p.id, packSeat});
            if (!g["Use"].empty() && button({798, 592, 234, 51}, "Use item", true,
                                            game.phase == Battle && game.actor == packSeat)) {
                resetInput();
                startItem(p.id);
            }
        }
        if(padUI::active)padUI::hints(477,690);else text("Drag to rearrange. Press R to rotate.", 720, 690, 21);
    }
    if (rotate && !p.worn()) {
        lastMoved = p.id;
        spinAt = now;
        rotation = ((moving < 0 ? p.r : rotation) + 1) % 4;
        if (moving >= 0) sound("Rotate item");
    }
    if (moving >= 0 || rotate && !p.worn()) {
        p.r = rotation;
        if (moving >= 0 && (abs(mouse.x - origin.x) + abs(mouse.y - origin.y) > 5)) {
            p.x = roundf((mouse.x - x) / cell - p.w() * .5f);
            p.y = roundf((mouse.y - y) / cell - p.h() * .5f);
        }
        p.x = clamp(p.x, 0, n - p.w());
        p.y = clamp(p.y, 0, n - p.h());
        draw(p, true);
        if ((release && abs(mouse.x-origin.x)+abs(mouse.y-origin.y)>5) || (press && over({x,y,360,360})) || moving < 0) {
            bool turnOnly = moving < 0;
            moving = -1;
            if (h.fits(p)) {
                const auto &old = h.bag[h.item(p.id)];
                bool shifted = old.x != p.x || old.y != p.y;
                if (!shifted && old.r == p.r) return;
                if (turnOnly) sound("Rotate item");
                else if (shifted) sound("Move item");
                send({Move, p.id, packSeat, -1, p.x, p.y, p.r});
                slideAt = now;
                lastMoved = p.id;
            } else
                toast("That space is blocked");
        }
    }
}
void miniPack() {
    int seat = game.phase == Battle && lobby->mine(game.actor) ? game.actor : lobby->seat();
    if (seat < 0)
        return;
    if (bagOpen) return;
    R r = packPreview();
    bool hot = over(r) && drag < 0 && !guide;
    padUI::focus(r);
    if (hot && (click(r) || mark(r))) {
        bagOpen = true;
        packStarted = now;
        picked=moving=pile=-1;packSeat = seat;
    }
    auto &h = game.u[seat];
    box(r, hot ? rgb(0x504162) : rgb(0x312a42), hot ? gold : rgb(0x79677b), 10, hot ? 3 : 2);
    icon(8, r.x + 49, r.cy(), 72);
    int n = h.size();
    float s = 64.f / n;
    for (int i = 0; i < n * n; i++)
        box({r.x + 102 + i % n * s, r.y + 5 + i / n * s, s - 1, s - 1}, rgb(0x171426), 0, 2);
    for (auto p : h.bag)
        if (!p.worn()) {
            R t = {r.x + 102 + p.x * s, r.y + 5 + p.y * s, p.w() * s - 1, p.h() * s - 1};
            box(t, rgb(0x58506b), rgb(0xb69155), 2, 1);
            inventoryArt(p,t,p.r*PI/2);
        }
    if (studio && !hot) mark(r);
}
void openPackPanel() {
    float t = clamp((now - packStarted) / .23f, 0.f, 1.f);
    float ease = 1 - powf(1 - t, 3);
    box({-margin,-padY,1440+2*margin,900+2*padY}, rgb(0x070516, int(183*ease)), 0, 0);
    padUI::stops.clear();
    if (t >= 1) {
        if(press && !over(center(720,132,710,60)) && !over(center(720,450,760,555)) && mode==None) {
            press=false; moving=pile=-1; bagOpen=false; return;
        }
        pack(false);
        return;
    }
    // Animate the live grid and item art together. Ignore panel input until it lands.
    int first = dl->VtxBuffer.Size;
    bool oldBlock = blockMark;
    blockMark = true;
    press = release = false;
    pack(false);
    blockMark = oldBlock;
    R r = packPreview();
    float zoom = .16f + .84f*ease + .042f*sinf(PI*t);
    for (int i = first; i < dl->VtxBuffer.Size; ++i) {
        auto &p = dl->VtxBuffer[i].pos;
        p.x = r.cx() + (720-r.cx())*ease + (p.x-720)*zoom;
        p.y = r.cy() + (450-r.cy())*ease + (p.y-450)*zoom;
    }
}
#include "supplies.hpp"
