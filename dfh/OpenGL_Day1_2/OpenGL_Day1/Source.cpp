#include <iostream>
#include <vector>
#include <cmath>
#include <gl/glew/glew.h>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>

using namespace std;

GLuint InitShader(const char* vertex_shader_file_name, const char* fragment_shader_file_name);

const int SEGMENTS = 36;
const int DESIGN_W = 1920, DESIGN_H = 1080;   // PSD canvas size: all menu coordinates are in this space
const int WIN_W = 1280, WIN_H = 720;          // actual window (scaled automatically by the view)

enum DrawingMode { Points, Lines, Circles };
DrawingMode drawing_mode = Circles;
enum Screen { MenuScreen, WheelScreen, SettingsScreen, CreditsScreen };

GLuint shaderId_Basic;
GLuint VAO_Circle, VBO_Circle;
float theta = 0.0f;





int Init()
{
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK) { cout << "glew error" << endl; getchar(); return 1; }
	cout << "Renderer: " << glGetString(GL_RENDERER) << endl;

	shaderId_Basic = InitShader("VS_Basic.glsl", "FS_Basic.glsl");   
	
	return 0;
}

void Update(float dt) { theta += 1.5f * dt; }



// ---------------------------------------------------------------- menu button
struct Button
{
	sf::Sprite idle, hover;
	sf::FloatRect area;   // clickable rectangle (the whole highlight bar)
};

int main()
{
	sf::ContextSettings settings;
	settings.depthBits = 24;
	settings.majorVersion = 3;
	settings.minorVersion = 3;
	sf::RenderWindow window(sf::VideoMode(WIN_W, WIN_H), "Main Menu", sf::Style::Close, settings);
	window.setVerticalSyncEnabled(true);

	if (Init()) return 1;

	// the view maps the PSD coordinates (1920x1080) onto the window, so Photoshop X/Y values work as they are
	sf::View menuView(sf::FloatRect(0.f, 0.f, (float)DESIGN_W, (float)DESIGN_H));
	window.setView(menuView);

	// ---- load the PNGs exported from the PSD (folder: menu_assets, next to the .glsl files)
	const char* names[4] = { "play", "settings", "credits", "exit" };
	const float posX[4] = { 509, 503, 509, 516 };   // text layer positions from the PSD
	const float posY[4] = { 420, 529, 638, 747 };

	sf::Texture titleTex, idleTex[4], hoverTex[4];
	if (!titleTex.loadFromFile("menu_assets/title.png")) cout << "title.png missing" << endl;
	sf::Sprite title(titleTex);
	title.setPosition(388.f, 200.f);

	Button btn[4];
	for (int i = 0; i < 4; i++)
	{
		string n = names[i];
		if (!idleTex[i].loadFromFile("menu_assets/btn_" + n + ".png"))       cout << "btn_" << n << ".png missing" << endl;
		if (!hoverTex[i].loadFromFile("menu_assets/btn_" + n + "_hover.png")) cout << "btn_" << n << "_hover.png missing" << endl;

		btn[i].idle.setTexture(idleTex[i]);
		btn[i].idle.setPosition(posX[i], posY[i]);
		btn[i].hover.setTexture(hoverTex[i]);
		btn[i].hover.setPosition(490.f, posY[i] - 24.f);       // highlight bar sits 24px above the text
		btn[i].area = sf::FloatRect(490.f, posY[i] - 24.f, 908.f, 94.f);
	}

	Screen screen = MenuScreen;
	int selected = 0;                 // keyboard selection (W/S or arrows + Enter)
	sf::Clock clock;

	while (window.isOpen())
	{
		float dt = clock.restart().asSeconds();

		// mouse position converted from window pixels to PSD coordinates
		sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window), menuView);

		sf::Event event;
		while (window.pollEvent(event))
		{
			if (event.type == sf::Event::Closed) window.close();

			if (screen == MenuScreen)
			{
				if (event.type == sf::Event::MouseMoved)
					for (int i = 0; i < 4; i++)
						if (btn[i].area.contains(mouse)) selected = i;

				int clicked = -1;
				if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
					for (int i = 0; i < 4; i++)
						if (btn[i].area.contains(mouse)) clicked = i;

				if (event.type == sf::Event::KeyPressed)
				{
					if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) selected = (selected + 3) % 4;
					if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) selected = (selected + 1) % 4;
					if (event.key.code == sf::Keyboard::Return) clicked = selected;
				}

				if (clicked == 0) screen = WheelScreen;
				if (clicked == 1) screen = SettingsScreen;
				if (clicked == 2) screen = CreditsScreen;
				if (clicked == 3) window.close();
			}
			else if (event.type == sf::Event::KeyPressed)
			{
				if (event.key.code == sf::Keyboard::Escape) screen = MenuScreen;
				if (screen == WheelScreen)
				{
					if (event.key.code == sf::Keyboard::Num1) drawing_mode = Points;
					if (event.key.code == sf::Keyboard::Num2) drawing_mode = Lines;
					if (event.key.code == sf::Keyboard::Num3) drawing_mode = Circles;
				}
			}
		}

		if (screen == WheelScreen)
		{
			Update(dt);
			window.setView(window.getDefaultView());   // plain pixel view for the OpenGL wheel
			
		}
		else
		{
			glClearColor(0.f, 0.f, 0.f, 1.f);
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			window.setView(menuView);
			window.pushGLStates();
			window.clear(sf::Color::Black);

			if (screen == MenuScreen)
			{
				window.draw(title);
				for (int i = 0; i < 4; i++)
					window.draw(i == selected ? btn[i].hover : btn[i].idle);
			}
			else
			{
				// placeholder pages: show the page name, press Esc to go back
				window.draw(title);
				int page = (screen == SettingsScreen) ? 1 : 2;
				sf::Sprite header(idleTex[page]);
				header.setPosition(509.f, 420.f);
				window.draw(header);
			}
			window.popGLStates();
		}

		window.display();
	}
	return 0;
}
