#include <windows.h> // Включва основния Windows API хедър.
#include <gdiplus.h> // Включва хедъра за GDI+ (графична библиотека).

// Задължително за Gdiplus::*
using namespace Gdiplus; // Използва пространството от имена на GDI+, за да може да се пишат Color, Rect и т.н.

// --- КОНСТАНТИ ---

#define TILE_SIZE 40                             // Ширина и височина на една плочка в пиксели.
#define MAP_WIDTH 21                             // Ширина на картата в плочки (клетки).
#define MAP_HEIGHT 21                            // Височина на картата в плочки (клетки).
#define VIEW_TILES_WIDTH 10                      // Колко плочки да се виждат по ширина на екрана.
#define VIEW_TILES_HEIGHT 10                     // Колко плочки да се виждат по височина на екрана.
#define SCREEN_WIDTH (VIEW_TILES_WIDTH * TILE_SIZE)  // Обща ширина на прозореца в пиксели (10 * 40 = 400).
#define SCREEN_HEIGHT (VIEW_TILES_HEIGHT * TILE_SIZE)// Обща височина на прозореца в пиксели (10 * 40 = 400).
#define PLAYER_SPEED 15                          // Стъпка на движение на играча в пиксели.

// --- ГЛОБАЛНИ/GDI+ ---

ULONG_PTR gdiplusToken;                          // Токен за инициализация на GDI+ (използва се от GdiplusStartup/Shutdown).
HWND g_hWnd = NULL;                              // Хендъл към главния прозорец на играта (използва се от WinAPI).

// --- СТРУКТУРИ ---

typedef struct {
	// [MAP_HEIGHT][MAP_WIDTH] се взимат от константите по-горе
	int data[MAP_HEIGHT][MAP_WIDTH];             // Масив за съхранение на данните на картата (1=стена, 0=път, 2=изход).
} TileMap;

typedef struct {
	int x; // posX                              // X-позиция на играча в пиксели.
	int y; // posY                              // Y-позиция на играча в пиксели.
} Player;

typedef struct {
	Player player;                               // Структура Player: текуща позиция на играча.
	TileMap map;                                 // Структура TileMap: данни за лабиринта.
	int camX; // cameraX                         // X-позиция на камерата (горния ляв ъгъл) в пиксели (световни координати).
	int camY; // cameraY                         // Y-позиция на камерата (горния ляв ъгъл) в пиксели (световни координати).
	BOOL gameWon;                                // Флаг, указващ дали играта е спечелена (FALSE/TRUE).
} GameState;

GameState g_gs; // Съкратено име за глобалното състояние (достъпно навсякъде).

// --- ПРОТОТИПИ ---

void InitMap(TileMap* m);                        // Инициализира картата m.
BOOL IsWall(const TileMap* m, int x, int y);     // Проверява дали клетката (x,y) на картата m е стена.
BOOL IsExit(const TileMap* m, int x, int y);     // Проверява дали клетката (x,y) на картата m е изход.
void InitPlayer(Player* p, int startX, int startY); // Инициализира играча p на координати (startX, startY) в плочки.
void MovePlayer(Player* p, int dx, int dy, const TileMap* m); // Премества играча p с (dx, dy) на картата m, като проверява за сблъсъци.
void UpdateCamera(GameState* gs);                // Изчислява позицията на камерата въз основа на позицията на играча gs->player.
void UpdateGame(GameState* gs);                  // Обновява логиката на играта (проверява за победа, обновява камерата).
void RenderGame(HDC hdc, const GameState* gs);   // Рисува (рендира) цялата игра в контекста hdc.
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam); // Главна функция за обработка на съобщения от Windows.

// --- ИМПЛЕМЕНТАЦИЯ ---

void InitMap(TileMap* m) { // m е указател към g_gs.map
	// Масивът initialMap се дефинира тук
	int initialMap[MAP_HEIGHT][MAP_WIDTH] = {
	{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
	{1,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,1,1,1},
	{1,0,1,1,0,1,0,0,1,1,1,0,1,1,1,0,1,0,1,1,1},
	{1,0,0,1,0,1,1,0,0,1,1,0,1,1,0,0,1,0,0,0,1},
	{1,1,0,1,0,1,1,1,0,0,1,0,1,0,0,1,1,1,1,0,1},
	{1,0,0,1,0,0,0,0,1,0,0,0,0,0,1,1,1,0,0,0,1},
	{1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,1,1},
	{1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,1,0,0,0,1},
	{1,1,1,1,1,1,0,1,1,1,1,1,0,1,1,0,1,1,1,0,1},
	{1,0,0,0,0,0,0,0,0,1,1,1,0,1,1,0,1,0,0,0,1},
	{1,0,1,0,1,1,1,1,0,0,0,0,0,1,1,0,1,0,1,1,1},
	{1,0,1,0,0,0,0,1,0,1,1,1,1,0,0,0,1,0,0,0,1},
	{1,0,1,1,1,1,0,1,0,1,1,1,0,0,1,0,1,1,1,0,1},
	{1,0,1,1,1,1,0,0,0,1,1,1,0,1,1,0,0,0,0,0,1},
	{1,0,1,1,1,1,1,1,0,0,0,1,0,1,1,1,1,1,1,1,1},
	{1,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0,1,1,1,1,1},
	{1,0,1,1,0,1,1,1,1,1,0,1,0,1,1,1,1,1,1,1,1},
	{1,0,1,1,0,1,1,1,1,1,0,1,0,0,0,0,0,0,0,0,2}, // изход
	{1,0,0,1,0,0,0,0,0,1,0,1,1,1,1,1,1,1,0,1,1},
	{1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1,1},
	{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
	};
	for (int i = 0; i < MAP_HEIGHT; i++) { // MAP_HEIGHT взима от константите
		for (int j = 0; j < MAP_WIDTH; j++) { // MAP_WIDTH взима от константите
			m->data[i][j] = initialMap[i][j]; // Копира данните от static масива в TileMap struct.
		}
	}
}

BOOL IsWall(const TileMap* m, int x, int y) { // m е указател към g_gs.map
	// MAP_WIDTH/HEIGHT взима от константите
	if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) return TRUE; // Вън от границите винаги е стена.
	return m->data[y][x] == 1; // Проверява стойността в масива (1 е стена).
}

BOOL IsExit(const TileMap* m, int x, int y) { // m е указател към g_gs.map
	// MAP_WIDTH/HEIGHT взима от константите
	if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) return FALSE; // Вън от границите не е изход.
	return m->data[y][x] == 2; // Проверява стойността в масива (2 е изход).
}

void InitPlayer(Player* p, int startX, int startY) { // p е указател към g_gs.player
	// TILE_SIZE взима от константите
	p->x = startX * TILE_SIZE; // Превръща координатите на плочки в пикселни координати.
	p->y = startY * TILE_SIZE; // Превръща координатите на плочки в пикселни координати.
}

void MovePlayer(Player* p, int dx, int dy, const TileMap* m) { // p е указател към g_gs.player, m към g_gs.map
	// --- Проверка за движение по X ---
	int nextX = p->x + dx; // Изчислява новата X позиция.
	// TILE_SIZE взима от константите
	int tileX_check = (nextX + TILE_SIZE / 2) / TILE_SIZE; // Изчислява X координатата на плочката, където ще бъде центърът на играча.
	int tileY_check = (p->y + TILE_SIZE / 2) / TILE_SIZE; // Изчислява текущата Y координата на плочката.

	if (!IsWall(m, tileX_check, tileY_check)) { // Извиква IsWall с g_gs.map и изчислените координати.
		p->x = nextX; // Ако не е стена, променя X позицията.
	}

	// --- Проверка за движение по Y ---
	int nextY = p->y + dy; // Изчислява новата Y позиция.
	// TILE_SIZE взима от константите
	tileX_check = (p->x + TILE_SIZE / 2) / TILE_SIZE; // Изчислява текущата X координата на плочката.
	tileY_check = (nextY + TILE_SIZE / 2) / TILE_SIZE; // Изчислява новата Y координата на плочката.

	if (!IsWall(m, tileX_check, tileY_check)) { // Извиква IsWall с g_gs.map и изчислените координати.
		p->y = nextY; // Ако не е стена, променя Y позицията.
	}
}

void UpdateCamera(GameState* gs) { // gs е указател към g_gs
	// SCREEN_WIDTH/HEIGHT и TILE_SIZE взимат от константите
	// Цел: центриране на камерата върху играча (gs->player.x)
	gs->camX = gs->player.x - (SCREEN_WIDTH / 2) + (TILE_SIZE / 2); // Изчислява X позицията на камерата.
	gs->camY = gs->player.y - (SCREEN_HEIGHT / 2) + (TILE_SIZE / 2); // Изчислява Y позицията на камерата.

	// Заключване на камерата
	// MAP_WIDTH/HEIGHT и TILE_SIZE взимат от константите
	int mapW = MAP_WIDTH * TILE_SIZE; // Обща ширина на картата в пиксели.
	int mapH = MAP_HEIGHT * TILE_SIZE; // Обща височина на картата в пиксели.

	// Проверка по X:
	if (gs->camX < 0) gs->camX = 0; // Ако камерата е извън лявата граница, заключва се на 0.
	// SCREEN_WIDTH взима от константите
	if (gs->camX > mapW - SCREEN_WIDTH) gs->camX = mapW - SCREEN_WIDTH; // Ако камерата е извън дясната граница, заключва се.

	// Проверка по Y:
	if (gs->camY < 0) gs->camY = 0; // Ако камерата е извън горната граница, заключва се на 0.
	// SCREEN_HEIGHT взима от константите
	if (gs->camY > mapH - SCREEN_HEIGHT) gs->camY = mapH - SCREEN_HEIGHT; // Ако камерата е извън долната граница, заключва се.
}

void UpdateGame(GameState* gs) { // gs е указател към g_gs
	if (gs->gameWon) return; // Ако е спечелена, излиза от функцията.

	UpdateCamera(gs); // Извиква функцията за обновяване на позицията на камерата.

	// TILE_SIZE взима от константите
	// Изчисляване на позицията на плочката, върху която се намира играчът.
	int tileX = (gs->player.x + TILE_SIZE / 2) / TILE_SIZE;
	int tileY = (gs->player.y + TILE_SIZE / 2) / TILE_SIZE;

	if (IsExit(&gs->map, tileX, tileY)) { // Извиква IsExit, за да провери дали плочката е изход.
		gs->gameWon = TRUE; // Задава флага за победа.
		// g_hWnd е глобалният хендъл към прозореца
		MessageBox(g_hWnd, L"ПОБЕДА!", L"THE END", MB_OK | MB_ICONINFORMATION); // Показва съобщение за победа.
		InvalidateRect(g_hWnd, NULL, FALSE); // Принуждава прозореца да се прерисува.
	}
}

void RenderGame(HDC hdc, const GameState* gs) { // hdc е контекстът за рисуване, gs е указател към g_gs
	// Използва се double buffering (рисуване в памет, после копиране) за елиминиране на трептенето.
	HDC memDC = CreateCompatibleDC(hdc); // Създава контекст в паметта.
	// SCREEN_WIDTH/HEIGHT взимат от константите
	HBITMAP hBitmap = CreateCompatibleBitmap(hdc, SCREEN_WIDTH, SCREEN_HEIGHT); // Създава Bitmap за контекста в паметта.
	HBITMAP hOld = (HBITMAP)SelectObject(memDC, hBitmap); // Асоциира Bitmap с контекста в паметта.

	Graphics graphics(memDC); // GDI+ обект, асоцииран с контекста в паметта.
	graphics.Clear(Color(255, 255, 255)); // Запълва фона с бял цвят.

	// --- Рендъринг на картата ---
	// MAP_HEIGHT/WIDTH взимат от константите
	for (int y = 0; y < MAP_HEIGHT; y++) {
		for (int x = 0; x < MAP_WIDTH; x++) {

			// TILE_SIZE, gs->camX/Y взимат от константите/g_gs
			// Преобразуване от световни координати (x*TILE_SIZE) към екранни координати (- gs->camX)
			int screenX = x * TILE_SIZE - gs->camX;
			int screenY = y * TILE_SIZE - gs->camY;

			// TILE_SIZE, SCREEN_WIDTH/HEIGHT взимат от константите
			// Проверка дали плочката е видима на екрана
			if (screenX >= -TILE_SIZE && screenX < SCREEN_WIDTH &&
				screenY >= -TILE_SIZE && screenY < SCREEN_HEIGHT)
			{
				SolidBrush brush(Color(255, 255, 255)); // Създава четка (бяла по подразбиране).
				// gs->map.data[y][x] взима стойността на плочката от g_gs
				if (gs->map.data[y][x] == 1) brush.SetColor(Color(0, 0, 0)); // Ако е стена (1), става черна.
				else if (gs->map.data[y][x] == 2) brush.SetColor(Color(0, 200, 0)); // Ако е изход (2), става зелена.

				// TILE_SIZE взима от константите
				Rect rect(screenX, screenY, TILE_SIZE, TILE_SIZE); // Създава правоъгълник на екранните координати.
				graphics.FillRectangle(&brush, rect); // Рисува плочката.
			}
		}
	}

	// --- Рендъринг на играча ---
	// gs->player.x/y, gs->camX/Y, TILE_SIZE взимат от g_gs/константите
	int playerCircleX = gs->player.x - gs->camX + TILE_SIZE / 10;
	int playerCircleY = gs->player.y - gs->camY + TILE_SIZE / 10;
	int playerCircleSize = TILE_SIZE * 3 / 4;

	SolidBrush playerBrush(Color(0, 0, 255)); // Създава синя четка.
	graphics.FillEllipse(&playerBrush, playerCircleX, playerCircleY, playerCircleSize, playerCircleSize); // Рисува играча като елипса (кръг).

	// --- Копиране на буфера на екрана ---
	// SCREEN_WIDTH/HEIGHT взимат от константите
	BitBlt(hdc, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, memDC, 0, 0, SRCCOPY); // Копира Bitmap от паметта (memDC) върху екрана (hdc).

	// --- Почистване на GDI обектите ---
	SelectObject(memDC, hOld); // Възстановява стария Bitmap в контекста в паметта.
	DeleteObject(hBitmap); // Изтрива Bitmap-а, който създадохме.
	DeleteDC(memDC); // Изтрива контекста в паметта.
}

// --- WINDOWS PROCEDURE ---
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	PAINTSTRUCT ps; // Структура за WM_PAINT
	HDC hdc; // Контекст за рисуване

	switch (message) { // Проверява типа на Windows съобщението
	case WM_CREATE: { // При създаване на прозореца
		GdiplusStartupInput gdiplusStartupInput = { 0 }; // Инициализира GDI+ структурата
		gdiplusStartupInput.GdiplusVersion = 1; // Указва версия
		GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL); // Инициализира GDI+
		SetTimer(hWnd, 1, 15, NULL); // Задава таймер, който ще изпраща WM_TIMER на всеки 15ms (за game loop).
		return 0;
	}
	case WM_PAINT: // При необходимост от прерисуване
		hdc = BeginPaint(hWnd, &ps); // Започва процеса на рисуване
		RenderGame(hdc, &g_gs); // Извиква функцията за рендиране, като подава контекста hdc и глобалното състояние g_gs.
		EndPaint(hWnd, &ps); // Завършва процеса на рисуване
		return 0;
	case WM_TIMER: // При изтичане на таймера (на всеки 15ms)
		UpdateGame(&g_gs); // Обновява логиката на играта (движение, камера, победа).
		InvalidateRect(hWnd, NULL, FALSE); // Принуждава прозореца да изпрати WM_PAINT за прерисуване.
		return 0;
	case WM_KEYDOWN: { // При натискане на клавиш
		if (g_gs.gameWon) break; // Ако е спечелена, игнорира натискането.
		int dx = 0, dy = 0; // Променливи за промяна на позицията
		switch (wParam) { // wParam съдържа кода на натиснатия клавиш
		case VK_ESCAPE: PostQuitMessage(0); break; // ESC излиза от играта.
			// PLAYER_SPEED взима от константите
		case VK_UP: case 'W': dy = -PLAYER_SPEED; break; // Нагоре
		case VK_DOWN: case 'S': dy = PLAYER_SPEED; break; // Надолу
		case VK_LEFT: case 'A': dx = -PLAYER_SPEED; break; // Наляво
		case VK_RIGHT: case 'D': dx = PLAYER_SPEED; break; // Надясно
		}
		if (dx != 0 || dy != 0) // Ако има движение
			MovePlayer(&g_gs.player, dx, dy, &g_gs.map); // Извиква MovePlayer с промяната и глобалната карта.
		return 0;
	}
	case WM_DESTROY: // При затваряне на прозореца
		KillTimer(hWnd, 1); // Спира таймера.
		GdiplusShutdown(gdiplusToken); // Затваря GDI+.
		PostQuitMessage(0); // Изпраща съобщение за край на програмата.
		return 0;
	}
	return DefWindowProc(hWnd, message, wParam, lParam); // Изпраща необработените съобщения към Windows.
}

// --- MAIN ENTRY POINT ---
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
	LPSTR lpCmdLine, int nCmdShow) {

	// Инициализация
	InitMap(&g_gs.map); // Инициализира картата в глобалното състояние g_gs.
	InitPlayer(&g_gs.player, 1, 1); // Инициализира играча на позиция (1, 1) в плочки.
	g_gs.gameWon = FALSE; // Задава, че играта не е спечелена.

	// --- Стъпки за създаване на Windows прозорец ---
	WNDCLASSEX wcex = { sizeof(WNDCLASSEX) }; // Дефинира класа на прозореца.
	wcex.style = CS_HREDRAW | CS_VREDRAW; // Стил: прерисувай, когато прозорецът се оразмерява.
	wcex.lpfnWndProc = WndProc; // Указател към функцията за обработка на съобщения.
	wcex.hInstance = hInstance; // Хендъл към текущия екземпляр на програмата.
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW); // Курсор: стандартна стрелка.
	wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); // Цвят на фона (почти не се използва заради GDI+).
	wcex.lpszClassName = L"MazeGameClass"; // Име на класа.

	if (!RegisterClassEx(&wcex)) return 1; // Регистрира класа в Windows.

	// SCREEN_WIDTH/HEIGHT взимат от константите
	RECT rect = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT }; // Желаните размери на клиентската област.
	AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, FALSE, 0); // Изчислява общия размер на прозореца, за да съдържа клиентската област с желания размер.

	// g_hWnd е глобалният хендъл
	g_hWnd = CreateWindow(L"MazeGameClass", L"GDI+ MazeRunner", // Създава самия прозорец.
		WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
		CW_USEDEFAULT, CW_USEDEFAULT,
		rect.right - rect.left, // Ширина от AdjustWindowRectEx
		rect.bottom - rect.top, // Височина от AdjustWindowRectEx
		NULL, NULL, hInstance, NULL);

	if (!g_hWnd) return 1;

	ShowWindow(g_hWnd, nCmdShow); // Показва прозореца.
	UpdateWindow(g_hWnd); // Принуждава първоначално прерисуване.

	// --- Цикъл за съобщения (Game Loop) ---
	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0)) { // Взима съобщения, докато не получи WM_QUIT.
		TranslateMessage(&msg); // Преобразува виртуалните кодове на клавиши в символни съобщения.
		DispatchMessage(&msg); // Изпраща съобщението към функцията WndProc.
	}
	return (int)msg.wParam; // Връща код за изход от програмата.
}