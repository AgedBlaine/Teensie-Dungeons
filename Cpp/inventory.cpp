#include "game.hpp"

bool Unit::fits(Piece p, int n) const {
    if (p.worn())
        return p.x == -1 && p.y == -1;
    if (!n)
        n = size();
    if (p.r < 0 || p.r > 3 || p.x < 0 || p.y < 0 || p.x > n - p.w() || p.y > n - p.h())
        return false;
    for (auto a : bag)
        if (!a.worn() && p.id != a.id && p.x < a.x + a.w() && p.y < a.y + a.h() && a.x < p.x + p.w() &&
            a.y < p.y + p.h())
            return false;
    return true;
}

optional<Piece> Unit::fit(int id) const {
    if (item(id) >= 0)
        return {};
    if (gear(id).value("LargerPack", false))
        return Piece{id, -1, -1};
    int n = size(), r = gear(id)["w"] > gear(id)["h"];
    for (int rot : {r, 1 - r})
        for (int j = 0; j < n * n; j++) {
            Piece p{id, j % n, j / n, rot};
            if (fits(p))
                return p;
        }
    return {};
}

void Unit::packFlasks() {
    if(!pendingFlasks) return;
    for(int id=0;id<dataSet["Gear"].size();id++){
        if(!gear(id).value("EmptyFlask",false)) continue;
        if(item(id)<0){
            auto slot=fit(id);
            if(!slot) return; // Hold the empties until a square opens.
            bag.push_back(*slot);
        }
        bag[item(id)].stored+=exchange(pendingFlasks,0);
        return;
    }
}

int Unit::funds() const {
    int n=0;
    for(auto p:bag) if(coin(p.id)) n+=p.stored;
    return n;
}

int Unit::newPile() const {
    for(int id=coinBase;coin(id);++id) if(item(id)<0) return id;
    return -1;
}

bool Unit::money(int delta) {
    if(delta < -funds()) return false;
    auto before=bag;
    for(auto &p:bag) if(coin(p.id)) {
        int amount=clamp(delta,-p.stored,goldStackLimit()-p.stored);
        p.stored+=amount;
        delta-=amount;
    }
    erase_if(bag,[](Piece p){return coin(p.id)&&!p.stored;});
    while(delta>0) {
        int id=newPile();
        if(id<0) {bag=before;return false;}
        auto p=fit(id);
        if(!p) {bag=before;return false;}
        p->stored=min(goldStackLimit(),delta);
        delta-=p->stored;
        bag.push_back(*p);
    }
    return true;
}
