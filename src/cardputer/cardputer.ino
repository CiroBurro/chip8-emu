/*
 * CHIP-8 Emulator - M5Stack Cardputer Version
 *
 * Embedded implementation for M5Stack Cardputer (ESP32).
 * Loads ROMs from SD card, renders to built-in display.
 */

extern "C" {
  #include "../../include/chip8.h"
}
#include "M5Cardputer.h"
#include <SPI.h>
#include <SD.h>

/* Enable debug logging over Serial */
#define DEBUG

/* SD card SPI pin definitions */
#define SD_SPI_SCK_PIN  40
#define SD_SPI_MISO_PIN 39
#define SD_SPI_MOSI_PIN 14
#define SD_SPI_CS_PIN   12

/* Function declarations */
void renderToCardputer(Chip8* chip8);
void findROMS(String startPath, std::vector<String>& romFiles);
String selectROM();
void loadROMFromSD(Chip8* chip);
void updateInput(Chip8* chip8);
void updateTimersWithSound(Chip8* chip8);
void printf_log(const char *format, ...);
void println_log(const char *str);

/* Display canvas for rendering */
M5Canvas canvas(&M5Cardputer.Display);

/* Display scaling factor (64x32 -> 192x96 with scale=3) */
const int scale = 3;
bool loaded_rom = false;      /* ROM loaded flag */
double last_timer_update;     /* Last timer update timestamp (ms) */

Chip8* chip8 = NULL;          /* CHIP-8 virtual machine instance */

void setup() {
  /* Initialize M5Stack Cardputer hardware */
  Serial.begin(115200);
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(1);

  /* Create sprite buffer for display */
  canvas.createSprite(64 * scale, 32 * scale);
  canvas.setTextSize(1.5);
  canvas.setTextScroll(true);

  /* Initialize SPI and SD card */
  SPI.begin(SD_SPI_SCK_PIN, SD_SPI_MISO_PIN, SD_SPI_MOSI_PIN, SD_SPI_CS_PIN);
  if (!SD.begin(SD_SPI_CS_PIN, SPI, 25000000)) {
    println_log("Card failed, or not present");
    while (1)
        ;
  }

  uint8_t cardType = SD.cardType();

  if (cardType == CARD_NONE) {
    println_log("No SD card attached");
    return;
  }

  last_timer_update = 0.0;
}

/* Main emulation loop */
void loop() {
  M5Cardputer.update();

  /* Load ROM if not already loaded */
  if (!loaded_rom) {
    if (chip8 != NULL) Chip8Free(chip8);

    chip8 = Chip8Init();

    #ifdef DEBUG
    println_log("Chip8 initialized");
    #endif

    loadROMFromSD(chip8);
    #ifdef DEBUG
    println_log("ROM loaded");
    #endif

    loaded_rom=true;
  }

  /* Poll keyboard input */
  updateInput(chip8);

  /* Execute 9 CPU cycles per frame (embedded timing adjustment) */
  for (int i = 0; i < 9; i++) {
    Chip8Cycle(chip8);
  }

  /* Update timers every 16ms (~60Hz) with sound output */
  if (millis() - last_timer_update >= 16) {
    updateTimersWithSound(chip8);
    last_timer_update = millis();
  }

  /* Render display */
  renderToCardputer(chip8);

  delay(1);
}
