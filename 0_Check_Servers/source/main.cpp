#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <switch.h>
#include <curl/curl.h>
#include <string>
#include <vector>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

// --- LÓGICA DE RED ---
size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

std::string obtenerDatosAPI(const char* url) {
    std::string buffer;
    CURL *curl = curl_easy_init();
    if(curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buffer);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_USERAGENT, "NextendoStatus/2.0");
        
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        
        if (res != CURLE_OK) return "ERROR";
    }
    return buffer;
}

int extraerJugadores(const std::string& json, const std::string& title_id) {
    if (json.empty() || json == "ERROR") return -1; 

    std::string busqueda = "\"" + title_id + "\":";
    size_t pos = json.find(busqueda);
    if (pos == std::string::npos) return 0;
    
    pos += busqueda.length();
    size_t fin = json.find(",", pos);
    if (fin == std::string::npos) fin = json.find("}", pos);
    
    if (fin != std::string::npos) {
        std::string numero_str = json.substr(pos, fin - pos);
        return atoi(numero_str.c_str());
    }
    return 0;
}

// --- HERRAMIENTA GRÁFICA PARA DIBUJAR TEXTO ---
void dibujarTexto(SDL_Renderer* renderer, TTF_Font* font, const char* texto, int x, int y, SDL_Color color) {
    SDL_Surface* surface = TTF_RenderUTF8_Blended(font, texto, color);
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_Rect rect = {x, y, surface->w, surface->h};
    SDL_RenderCopy(renderer, texture, NULL, &rect);
    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}

// --- ESTRUCTURA PARA NUESTROS JUEGOS ---
struct Juego {
    const char* nombre;
    const char* id;
};

int main(int argc, char **argv) {
    socketInitializeDefault();
    plInitialize(PlServiceType_User); 
    
    PadState pad;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);

    SDL_Init(SDL_INIT_VIDEO);
    TTF_Init();
    SDL_Window* window = SDL_CreateWindow("UI", 0, 0, 1280, 720, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    PlFontData fontData;
    plGetSharedFontByType(&fontData, PlSharedFontType_Standard);
    TTF_Font* fontTitulo = TTF_OpenFontRW(SDL_RWFromMem(fontData.address, fontData.size), 1, 40);
    TTF_Font* fontTexto = TTF_OpenFontRW(SDL_RWFromMem(fontData.address, fontData.size), 1, 26);

    // Pantalla de carga inicial
    SDL_SetRenderDrawColor(renderer, 25, 25, 30, 255); 
    SDL_RenderClear(renderer);
    dibujarTexto(renderer, fontTitulo, "Conectando con Nextendo Network...", 80, 330, {255, 255, 255, 255});
    SDL_RenderPresent(renderer);

    const char* url_api = "https://www.nextendo.network/api/online-counts";
    std::string datos = obtenerDatosAPI(url_api);

    std::vector<Juego> listaJuegos = {
        {"Mario Kart 8 Deluxe", "0100152000022000"},
        {"Splatoon 2", "01003bc0000a0000"},
        {"Super Smash Bros. Ultimate", "01006a800016e000"},
        {"Animal Crossing: New Horizons", "01006f8002326000"},
        {"Luigi's Mansion 3", "0100dca0064a6000"}
    };

    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 kDown = padGetButtonsDown(&pad);

        // Salida limpia al Homebrew Menu
        if (kDown & HidNpadButton_Plus) break;

        // BOTÓN ACTUALIZAR: Ahora es [A]
        if (kDown & HidNpadButton_A) {
            SDL_SetRenderDrawColor(renderer, 25, 25, 30, 255);
            SDL_RenderClear(renderer);
            dibujarTexto(renderer, fontTitulo, "Actualizando servidores...", 80, 330, {255, 255, 255, 255});
            SDL_RenderPresent(renderer);

            datos = obtenerDatosAPI(url_api);
        }

        // Pintar fondo base
        SDL_SetRenderDrawColor(renderer, 25, 25, 30, 255); 
        SDL_RenderClear(renderer);

        dibujarTexto(renderer, fontTitulo, "Estado de Servidores", 80, 50, {255, 255, 255, 255});
        
        // Textos de los controles actualizados
        dibujarTexto(renderer, fontTexto, "[A] Actualizar datos   |   [+] Volver al menu", 700, 60, {150, 150, 160, 255});

        int y_pos = 140;
        for (const auto& juego : listaJuegos) {
            SDL_Rect tarjeta = {80, y_pos, 1120, 70};
            SDL_SetRenderDrawColor(renderer, 40, 40, 48, 255);
            SDL_RenderFillRect(renderer, &tarjeta);

            SDL_Rect borde = {80, y_pos, 8, 70};
            SDL_SetRenderDrawColor(renderer, 0, 200, 150, 255);
            SDL_RenderFillRect(renderer, &borde);

            dibujarTexto(renderer, fontTexto, juego.nombre, 120, y_pos + 20, {255, 255, 255, 255});

            int jugadores = extraerJugadores(datos, juego.id);
            
            if (jugadores > 0) {
                dibujarTexto(renderer, fontTexto, "En linea", 650, y_pos + 20, {0, 220, 150, 255});
                std::string jug_texto = std::to_string(jugadores) + " jugadores";
                dibujarTexto(renderer, fontTexto, jug_texto.c_str(), 900, y_pos + 20, {200, 200, 210, 255});
            } else if (jugadores == 0) {
                dibujarTexto(renderer, fontTexto, "Sin gente", 650, y_pos + 20, {255, 80, 80, 255}); 
                dibujarTexto(renderer, fontTexto, "0 jugadores", 900, y_pos + 20, {120, 120, 130, 255}); 
            } else {
                dibujarTexto(renderer, fontTexto, "Error de red", 650, y_pos + 20, {255, 200, 0, 255}); 
                dibujarTexto(renderer, fontTexto, "Presiona [A] para reintentar", 900, y_pos + 20, {150, 150, 160, 255}); 
            }

            y_pos += 90; 
        }

        SDL_RenderPresent(renderer);
    }

    TTF_CloseFont(fontTitulo);
    TTF_CloseFont(fontTexto);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    plExit();
    socketExit();

    return 0;
}