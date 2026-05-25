#include <windows.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <string>

#define WINDOW_WIDTH 480
#define WINDOW_HEIGHT 640
#define PLAYER_SPEED 8
#define BULLET_SPEED 12
#define ENEMY_SPEED 4
#define ENEMY_SPAWN_INTERVAL 60
#define BULLET_FIRE_INTERVAL 15
#define EXPLOSION_DURATION 20

struct GameObject {
    int x, y, w, h;
    bool active;
};

struct Explosion {
    int x, y, frame;
    bool active;
};

struct IsNotActive {
    bool operator()(GameObject& o) { return !o.active; }
};

struct IsExplosionNotActive {
    bool operator()(Explosion& e) { return !e.active; }
};

GameObject player;
std::vector<GameObject> bullets;
std::vector<GameObject> enemies;
std::vector<Explosion> explosions;
int score = 0;
int frameCount = 0;
bool gameOver = false;
HDC hdcBuffer;
HBITMAP hbmBuffer;
RECT clientRect;

void InitGame() {
    score = 0;
    frameCount = 0;
    gameOver = false;
    bullets.clear();
    enemies.clear();
    explosions.clear();

    player.x = WINDOW_WIDTH / 2 - 25;
    player.y = WINDOW_HEIGHT - 100;
    player.w = 50;
    player.h = 50;
    player.active = true;
}

bool CheckCollision(GameObject& a, GameObject& b) {
    return a.x < b.x + b.w &&
           a.x + a.w > b.x &&
           a.y < b.y + b.h &&
           a.y + a.h > b.y;
}

void FireBullet() {
    if (gameOver || !player.active) return;
    GameObject bullet;
    bullet.x = player.x + player.w / 2 - 3;
    bullet.y = player.y - 10;
    bullet.w = 6;
    bullet.h = 15;
    bullet.active = true;
    bullets.push_back(bullet);
}

void SpawnEnemy() {
    if (gameOver) return;
    GameObject enemy;
    enemy.w = 40;
    enemy.h = 40;
    enemy.x = rand() % (WINDOW_WIDTH - enemy.w);
    enemy.y = -enemy.h;
    enemy.active = true;
    enemies.push_back(enemy);
}

void CreateExplosion(int x, int y) {
    Explosion exp;
    exp.x = x;
    exp.y = y;
    exp.frame = 0;
    exp.active = true;
    explosions.push_back(exp);
}

void UpdateGame() {
    size_t i;
    frameCount++;

    if (gameOver) return;

    if (GetAsyncKeyState(VK_LEFT) & 0x8000) {
        player.x -= PLAYER_SPEED;
        if (player.x < 0) player.x = 0;
    }
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000) {
        player.x += PLAYER_SPEED;
        if (player.x > WINDOW_WIDTH - player.w) player.x = WINDOW_WIDTH - player.w;
    }
    if (GetAsyncKeyState(VK_UP) & 0x8000) {
        player.y -= PLAYER_SPEED;
        if (player.y < 0) player.y = 0;
    }
    if (GetAsyncKeyState(VK_DOWN) & 0x8000) {
        player.y += PLAYER_SPEED;
        if (player.y > WINDOW_HEIGHT - player.h) player.y = WINDOW_HEIGHT - player.h;
    }

    if (frameCount % BULLET_FIRE_INTERVAL == 0) {
        FireBullet();
    }

    if (frameCount % ENEMY_SPAWN_INTERVAL == 0) {
        SpawnEnemy();
    }

    for (i = 0; i < bullets.size(); i++) {
        if (bullets[i].active) {
            bullets[i].y -= BULLET_SPEED;
            if (bullets[i].y < -bullets[i].h) {
                bullets[i].active = false;
            }
        }
    }

    for (i = 0; i < enemies.size(); i++) {
        if (enemies[i].active) {
            enemies[i].y += ENEMY_SPEED;
            if (enemies[i].y > WINDOW_HEIGHT) {
                enemies[i].active = false;
            }
        }
    }

    for (i = 0; i < explosions.size(); i++) {
        if (explosions[i].active) {
            explosions[i].frame++;
            if (explosions[i].frame >= EXPLOSION_DURATION) {
                explosions[i].active = false;
            }
        }
    }

    size_t j;
    for (i = 0; i < bullets.size(); i++) {
        if (!bullets[i].active) continue;
        for (j = 0; j < enemies.size(); j++) {
            if (!enemies[j].active) continue;
            if (CheckCollision(bullets[i], enemies[j])) {
                bullets[i].active = false;
                enemies[j].active = false;
                score += 10;
                CreateExplosion(enemies[j].x + enemies[j].w / 2, enemies[j].y + enemies[j].h / 2);
            }
        }
    }

    for (i = 0; i < enemies.size(); i++) {
        if (!enemies[i].active) continue;
        if (CheckCollision(player, enemies[i])) {
            gameOver = true;
            CreateExplosion(player.x + player.w / 2, player.y + player.h / 2);
            player.active = false;
        }
    }

    bullets.erase(std::remove_if(bullets.begin(), bullets.end(), IsNotActive()), bullets.end());
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), IsNotActive()), enemies.end());
    explosions.erase(std::remove_if(explosions.begin(), explosions.end(), IsExplosionNotActive()), explosions.end());
}

void DrawPlayer(HDC hdc) {
    if (!player.active) return;
    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 200, 255));
    HBRUSH hBrush = CreateSolidBrush(RGB(0, 150, 255));
    SelectObject(hdc, hPen);
    SelectObject(hdc, hBrush);

    POINT pts[] = {
        {player.x + player.w / 2, player.y},
        {player.x, player.y + player.h},
        {player.x + player.w / 4, player.y + player.h * 3 / 4},
        {player.x + player.w / 2, player.y + player.h * 4 / 5},
        {player.x + player.w * 3 / 4, player.y + player.h * 3 / 4},
        {player.x + player.w, player.y + player.h}
    };
    Polygon(hdc, pts, 6);

    HBRUSH hFireBrush = CreateSolidBrush(RGB(255, 100, 0));
    SelectObject(hdc, hFireBrush);
    int flameH = 8 + (rand() % 8);
    RECT flame = {
        player.x + player.w / 2 - 6,
        player.y + player.h,
        player.x + player.w / 2 + 6,
        player.y + player.h + flameH
    };
    Ellipse(hdc, flame.left, flame.top, flame.right, flame.bottom);

    DeleteObject(hPen);
    DeleteObject(hBrush);
    DeleteObject(hFireBrush);
}

void DrawEnemy(HDC hdc, GameObject& enemy) {
    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
    HBRUSH hBrush = CreateSolidBrush(RGB(200, 0, 0));
    SelectObject(hdc, hPen);
    SelectObject(hdc, hBrush);

    POINT pts[] = {
        {enemy.x + enemy.w / 2, enemy.y + enemy.h},
        {enemy.x, enemy.y},
        {enemy.x + enemy.w / 4, enemy.y + enemy.h / 4},
        {enemy.x + enemy.w / 2, enemy.y + enemy.h / 5},
        {enemy.x + enemy.w * 3 / 4, enemy.y + enemy.h / 4},
        {enemy.x + enemy.w, enemy.y}
    };
    Polygon(hdc, pts, 6);

    DeleteObject(hPen);
    DeleteObject(hBrush);
}

void DrawBullet(HDC hdc, GameObject& bullet) {
    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(255, 255, 0));
    HBRUSH hBrush = CreateSolidBrush(RGB(255, 255, 0));
    SelectObject(hdc, hPen);
    SelectObject(hdc, hBrush);
    Ellipse(hdc, bullet.x, bullet.y, bullet.x + bullet.w, bullet.y + bullet.h);
    DeleteObject(hPen);
    DeleteObject(hBrush);
}

void DrawExplosion(HDC hdc, Explosion& exp) {
    int maxRadius = 35;
    int radius = (exp.frame * maxRadius) / EXPLOSION_DURATION;

    int i;
    for (i = 3; i > 0; i--) {
        int r = radius * i / 3;
        COLORREF color;
        if (i == 3) color = RGB(255, 200, 0);
        else if (i == 2) color = RGB(255, 100, 0);
        else color = RGB(255, 0, 0);

        HPEN hPen = CreatePen(PS_SOLID, 2, color);
        HBRUSH hBrush = CreateSolidBrush(color);
        SelectObject(hdc, hPen);
        SelectObject(hdc, hBrush);
        Ellipse(hdc, exp.x - r, exp.y - r, exp.x + r, exp.y + r);
        DeleteObject(hPen);
        DeleteObject(hBrush);
    }
}

void DrawScore(HDC hdc) {
    char scoreText[64];
    wsprintf(scoreText, "Score: %d", score);

    HFONT hFont = CreateFont(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial");
    SelectObject(hdc, hFont);
    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkMode(hdc, TRANSPARENT);
    TextOut(hdc, 15, 15, scoreText, lstrlen(scoreText));
    DeleteObject(hFont);
}

void DrawGameOver(HDC hdc) {
    HFONT hFont = CreateFont(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial");
    SelectObject(hdc, hFont);
    SetTextColor(hdc, RGB(255, 50, 50));
    SetBkMode(hdc, TRANSPARENT);
    TextOut(hdc, WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 - 40, "GAME OVER", 9);
    DeleteObject(hFont);

    HFONT hFont2 = CreateFont(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial");
    SelectObject(hdc, hFont2);
    SetTextColor(hdc, RGB(255, 255, 255));

    char restartText[] = "Press R to Restart";
    TextOut(hdc, WINDOW_WIDTH / 2 - 90, WINDOW_HEIGHT / 2 + 30, restartText, lstrlen(restartText));
    DeleteObject(hFont2);
}

void Render(HWND hWnd) {
    HDC hdc = GetDC(hWnd);
    GetClientRect(hWnd, &clientRect);

    HBRUSH hBgBrush = CreateSolidBrush(RGB(10, 10, 40));
    FillRect(hdcBuffer, &clientRect, hBgBrush);
    DeleteObject(hBgBrush);

    size_t i;
    for (i = 0; i < bullets.size(); i++) {
        if (bullets[i].active) {
            DrawBullet(hdcBuffer, bullets[i]);
        }
    }

    for (i = 0; i < enemies.size(); i++) {
        if (enemies[i].active) {
            DrawEnemy(hdcBuffer, enemies[i]);
        }
    }

    DrawPlayer(hdcBuffer);

    for (i = 0; i < explosions.size(); i++) {
        if (explosions[i].active) {
            DrawExplosion(hdcBuffer, explosions[i]);
        }
    }

    DrawScore(hdcBuffer);

    if (gameOver) {
        DrawGameOver(hdcBuffer);
    }

    BitBlt(hdc, 0, 0, clientRect.right, clientRect.bottom, hdcBuffer, 0, 0, SRCCOPY);
    ReleaseDC(hWnd, hdc);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
    {
        HDC hdc = GetDC(hWnd);
        GetClientRect(hWnd, &clientRect);
        hdcBuffer = CreateCompatibleDC(hdc);
        hbmBuffer = CreateCompatibleBitmap(hdc, WINDOW_WIDTH, WINDOW_HEIGHT);
        SelectObject(hdcBuffer, hbmBuffer);
        ReleaseDC(hWnd, hdc);
        srand((unsigned)time(NULL));
        InitGame();
        SetTimer(hWnd, 1, 16, NULL);
    }
    break;
    case WM_TIMER:
        if (wParam == 1) {
            if (GetAsyncKeyState('R') & 0x8000) {
                InitGame();
            }
            UpdateGame();
            Render(hWnd);
        }
        break;
    case WM_KEYDOWN:
        if (wParam == 'R' || wParam == 'r') {
            InitGame();
        }
        break;
    case WM_DESTROY:
        DeleteDC(hdcBuffer);
        DeleteObject(hbmBuffer);
        KillTimer(hWnd, 1);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "PlaneGameClass";

    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);

    RegisterClass(&wc);

    RECT rect = {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT};
    AdjustWindowRect(&rect, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    HWND hWnd = CreateWindowEx(
        0,
        CLASS_NAME,
        "Plane War",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        NULL, NULL, hInstance, NULL
    );

    if (!hWnd) {
        return 0;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
