#pragma once
namespace rollingTray {
constexpr float openTime = .19f, tumble = .89f, hold = .17f, closeTime = .26f;
constexpr float duration = openTime + tumble + hold + closeTime;
float ease(float p) {
    p = clamp(p, 0.f, 1.f);
    return p * p * (3 - 2 * p);
}
float expansion(float age) {
    return ease(age / openTime) * (1 - ease((age - openTime - tumble - hold) / closeTime));
}
P rest(int i, int n) {
    int cols = n == 3 ? 3 : n <= 4 ? 2 : n <= 9 ? 3 : n<=16?4:int(ceil(sqrtf(float(n)))), rows = (n + cols - 1) / cols;
    int width = min(cols, n - (i / cols) * cols);
    return {188 + (i % cols - (width - 1) * .5f) * min(116.f, 280.f / cols),
            699 + (i / cols - (rows - 1) * .5f) * 198 / rows};
}
float normalSize(int n) { return n>16 ? 155.f/ceil(sqrtf(float(n))) : n > 12 ? 38 : n > 6 ? 51 : n == 4 ? 72 : 62; }
Q restingPose(int i, int value) {
    return QuaternionMultiply(QuaternionFromEuler(.18f, -.16f, i % 2 ? .11f : -.1f), faceRotation(value));
}
vector<int> tracks;
float size;
bool active() {
    return (game.phase == Battle || game.phase == Enemy) && !tracks.empty() && rollAge() < duration;
}
// Render the same rigid body tracks that resolved this turn.
void begin() {
    tracks.clear();
    bodies.resize(game.dice.size());
    int n = game.dice.size();
    for (int i = 0; i < n; ++i)
        if (game.loose(i)) {
            if(!game.borrowed(i)) fx::rollHits(motion.at(i), openTime, tumble);
            bodies[i] = {rest(i,n), {}, normalSize(n)};
            tracks.push_back(i);
        }
    size = trayScale(n);
}
void draw() {
    float age = rollAge(), k = expansion(age);
    float progress = clamp((age - openTime) / tumble, 0.f, 1.f);
    int frame = min(144, int(progress * 144));
    float cx = 188 + 532 * k, cy = 728 - 278 * k;
    float w = 326 * (1 + k), h = 296 * (1 + k);
    box({0, 0, 1440, 900}, rgb(0x080519, int(153 * k)), 0, 0);
    box(center(cx, cy + 11 * k, w + 8 * k, h + 8 * k), rgb(0x070614, 145), 0, 20 + 18 * k);
    box(center(cx, cy, w, h), rgb(0x75442d), ink, 18 + 18 * k, 5);
    box(center(cx, cy - 3 * k, w - 12 * k, h - 17 * k), rgb(0x203b46), rgb(0xd39754), 18 + 12 * k, 4 * k);
    if (k > .02f) {
        box(center(cx, cy - 3 * k, w - 37 * k, h - 42 * k), 0, rgb(0x65acaa, int(115 * k)), 20, 2);
        for (int sign : {-1, 1})
            for (int side : {-1, 1})
                circle(cx + sign * (w / 2 - 15), cy + side * (h / 2 - 15) - 3 * k, 4 * k, gold);
    }
    int n = game.dice.size();
    stable_sort(tracks.begin(),tracks.end(),[&](int a,int b) {
        if(game.borrowed(a)||game.borrowed(b)) return !game.borrowed(a);
        return motion[a].centers[frame].z < motion[b].centers[frame].z;
    });
    for (int i : tracks) {
        int v = game.dice[i];
        if (!game.loose(i))
            continue;
        P home = rest(i, n);
        float x = cx + (home.x - 188) * (1 + k), y = cy + (home.y - 728) * (1 + k);
        float settle = ease((progress - .76f) / .24f);
        float s = normalSize(n) + (size - normalSize(n)) * k;
        float lift = game.borrowed(i)?0:motion[i].lift[frame] * k * (1 - settle);
        if (!game.borrowed(i) && age >= openTime && progress < 1) {
            x += (cx + motion[i].centers[frame].x * size - x) * (1 - settle);
            y += (cy + motion[i].centers[frame].y * size - y) * (1 - settle);
        }
        dl->AddEllipseFilled({x, y + s * .24f}, {s * .64f, s * .39f}, rgb(0x060815, int(115 - 55 * lift)));
        if(game.borrowed(i)){
            combatDie(i,x,y,s*(1+.07f*sinf(now*5+i)),v,{});
            continue;
        }
        Q q = motion[i].frames[frame];
        Q final = restingPose(i, v);
        if (progress >= 1)
            q = final;
        else if (frame >= 132)
            q = QuaternionSlerp(q, final, ease((frame - 132) / 12.f));
        combatDie(i,x, y - lift * 26, s * (1 + .065f * lift), v, q);
    }
}
} // namespace rollingTray
