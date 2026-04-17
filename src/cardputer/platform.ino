/*
 * UI and Rendering for M5Stack Cardputer
 *
 * Handles display rendering, ROM selection UI, and keyboard input.
 */

/* Render CHIP-8 display to Cardputer screen with centering */
void renderToCardputer(Chip8* chip8) {
    canvas.fillScreen(BLACK);
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 64; x++) {
            if (chip8->display[x + (y * 64)]) {
                canvas.fillRect(x*scale, y*scale, scale, scale, GREEN);
            }
        }
    }

    /* Center display on Cardputer screen (240x135) */
    int offsetX = (240 - (64 * scale)) / 2;
    int offsetY = (135 - (32 * scale)) / 2;

    canvas.pushSprite(offsetX, offsetY);
}

/* Find ROM files (.ch8) on SD card */
void findROMS(String path, std::vector<String>& romFiles) {
    File dir = SD.open(path);
    if (!dir) {
        return;
    }

    File file = dir.openNextFile();
    while (file) {
        String name = file.name();
        String fullPath = path + (path.endsWith("/") ? "" : "/") + name;
        String lowerName = name;
        lowerName.toLowerCase();
        if (lowerName.endsWith(".ch8")) {
            romFiles.push_back(fullPath);
            #ifdef DEBUG
            printf_log("Rom added: %s\n", fullPath);
            #endif
        }
        file.close();
        file = dir.openNextFile();

        vTaskDelay(1);
    }
    #ifdef DEBUG
    printf_log("dir processed: %s\n", dir.name());
    #endif
    dir.close();

}

/* Display ROM selection menu and return path of selected ROM */
String selectROM() {
    std::vector<String> romFiles;

    /* Display "Scanning..." message */
    canvas.fillScreen(BLACK);
    M5Cardputer.Display.clear();
    canvas.setCursor(10, 10);
    canvas.println("Scanning SD card...");
    canvas.pushSprite(0, 0);

    /* Search for ROMs in common directories */
    findROMS("/", romFiles);
    findROMS("/roms", romFiles);
    findROMS("/chip8", romFiles);

    /* Handle case where no ROMs are found */
    if (romFiles.empty()) {
        canvas.fillScreen(BLACK);
        M5Cardputer.Display.clear();
        canvas.setCursor(10, 10);
        canvas.println("No ROMs found!");
        canvas.pushSprite(0, 0);
        delay(2000);
        return "";
    }

    int selected = 0;
    int numFiles = romFiles.size();

    /* ROM selection loop */
    while (true) {
        M5Cardputer.update();

        /* Render menu */
        canvas.fillScreen(BLACK);
        canvas.setCursor(10, 10);
        canvas.setTextColor(YELLOW);
        canvas.println("--- SELECT ROM ---");

        for (int i = 0; i < numFiles; i++) {
            String fullPath = romFiles[i];
            String fileName = fullPath.substring(fullPath.lastIndexOf("/") + 1);

            /* Highlight selected item */
            if (i == selected) {
                canvas.setTextColor(GREEN);
                canvas.print("> ");
            } else {
                canvas.setTextColor(WHITE);
                canvas.print("  ");
            }

            canvas.println(fileName);
        }

        canvas.pushSprite(0, 0);

        /* Handle keyboard navigation */
        if (M5Cardputer.Keyboard.isKeyPressed(';')) {
            selected = (selected - 1 + numFiles) % numFiles; /* Up */
            delay(150);
        }
        if (M5Cardputer.Keyboard.isKeyPressed('.')) {
            selected = (selected + 1) % numFiles;            /* Down */
            delay(150);
        }

        /* Handle selection */
        if (M5Cardputer.Keyboard.isKeyPressed(KEY_ENTER)) {
            M5Cardputer.Display.clear();
            canvas.fillScreen(BLACK);
            canvas.setCursor(10, 10);
            canvas.printf("Loading: %s", romFiles[selected].substring(romFiles[selected].lastIndexOf("/") + 1).c_str());
            canvas.pushSprite(0, 0);
            delay(500);
            return romFiles[selected];
        }

        delay(10);
    }
}

/* Load selected ROM from SD card into CHIP-8 memory */
void loadROMFromSD(Chip8* chip) {
    String path = selectROM();
    File romFile = SD.open(path);
    if (!romFile) {
        println_log("[!] Failed to open ROM!");
        return;
    }

    /* Read ROM file into memory, capped at available space (3584 bytes) */
    size_t fileSize = romFile.size();
    if (fileSize > 3584) fileSize = 3584;

    romFile.read(chip->memory + 0x200, fileSize);
    #ifdef DEBUG
    println_log("ROM read");
    #endif
    romFile.close();
    M5Cardputer.Display.clear();
}


/* Map Cardputer keyboard to CHIP-8 keypad and handle reset */
void updateInput(Chip8* chip8) {
  /* Keyboard mapping: CHIP-8 hex keypad layout */
  char keyboard_map[16] = {
    'x', '1', '2', '3',  /* 0, 1, 2, 3 */
    'q', 'w', 'e', 'a',  /* 4, 5, 6, 7 */
    's', 'd', 'z', 'c',  /* 8, 9, A, B */
    '4', 'r', 'f', 'v'   /* C, D, E, F */
  };

  for (int i = 0; i < 16; i++) {
    chip8->keypad[i] = M5Cardputer.Keyboard.isKeyPressed(keyboard_map[i]);
    #ifdef DEBUG
    if(chip8->keypad[i]) printf_log("Key pressed: %c\n", keyboard_map[i]);
    #endif
  }

  /* Reset to ROM selection menu */
  if (M5Cardputer.Keyboard.isKeyPressed('`') || M5Cardputer.Keyboard.isKeyPressed(KEY_BACKSPACE)) loaded_rom = false;
}

/* Update timers and generate sound for sound timer */
void updateTimersWithSound(Chip8* chip8) {
    if (chip8->delay_timer > 0) chip8->delay_timer--;
    if (chip8->sound_timer > 0) {
        M5Cardputer.Speaker.tone(1000, 10);
        chip8->sound_timer--;
    }
}
