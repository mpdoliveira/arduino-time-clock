#include <Keypad.h>
#include <LiquidCrystal.h>
#include <string.h>
#include <Ds1302.h>
#include <MFRC522.h>

// DEFINES
#define MAX_INPUT 16
#define MIN_PASSWORD 5
#define MAX_PASSWORD MAX_INPUT

#define MAX_REGISTRATION 10
#define MAX_UID 10
#define MAX_TUTORS 30

#define NOT_FOUND 255

// CLASS DEFINITIONS
class Tutor
{
public:
  bool active;
  char registration[MAX_REGISTRATION + 1];
  byte uidByte[MAX_UID + 1];
};

enum Mode : byte
{
  IDLE_MODE,
  ACTIVE_MODE,
  AUTH_MODE,
  ADMIN_MODE,
  CLOCK_MODE,
  PASSWORD_SET_MODE,
  REGISTER_MODE
};

// PIN DEFINITIONS
// Keypad pins
#define KEYPAD_ROWS 4
#define KEYPAD_COLS 4

// LCD display pins
#define RS_PIN_LCD 31
#define E_PIN_LCD 30
#define D4_PIN_LCD 34
#define D5_PIN_LCD 35
#define D6_PIN_LCD 32
#define D7_PIN_LCD 33

// Clock Module pins
#define DAT_PIN_TIME 37
#define RST_PIN_TIME 36
#define CLK_PIN_TIME 39

// RFID Module pins
#define RST_PIN_RFID 5
#define SS_PIN_RFID 53

// HARDWARE CONFIGURATION / SETUP
// Keypad module
char hexaKeys[KEYPAD_ROWS][KEYPAD_COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}};

const byte rowPins[KEYPAD_ROWS] = {22, 24, 26, 28};
const byte colPins[KEYPAD_COLS] = {23, 25, 27, 29};

Keypad keypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, KEYPAD_ROWS, KEYPAD_COLS);

// LCD module
LiquidCrystal lcd(RS_PIN_LCD, E_PIN_LCD, D4_PIN_LCD, D5_PIN_LCD, D6_PIN_LCD, D7_PIN_LCD);

// Real time module
Ds1302 rtc(RST_PIN_TIME, CLK_PIN_TIME, DAT_PIN_TIME);

// RFID module
MFRC522 mfrc522(SS_PIN_RFID, RST_PIN_RFID);

// GLOBAL INTERNAL STORAGE

unsigned long lastMillis = 0;

byte currMode = IDLE_MODE;
bool adminPageNum = 0;

char password[MAX_PASSWORD] = "00000";

byte activeTutors = 0;

char inputDigits[MAX_INPUT + 1] = "";
byte nextIndex = 0;

byte nextTutor = 0;
Tutor tutors[MAX_TUTORS];

// PAGES
void defaultPage()
{
  lcd.noBlink();
  lcd.clear();
  lcd.setCursor(0, 0);
  Ds1302::DateTime now;
  rtc.getDateTime(&now);
  if (now.hour < 10) lcd.print('0');
  lcd.print(String(now.hour));
  lcd.print(":");
  if (now.minute < 10) lcd.print('0');
  lcd.print(String(now.minute));
  lcd.setCursor(0, 1);
  lcd.print("Tutoring: ");
  lcd.print(activeTutors);
}

void titlePage(const char *title)
{
  if (strlen(title) > MAX_INPUT)
  {
    return;
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(title);
  lcd.setCursor(0, 1);
}

void adminPage()
{
  lcd.noBlink();
  lcd.clear();
  lcd.setCursor(0, 0);
  if (adminPageNum == 0)
  {
    lcd.print("1.relog 2.zerar");
    lcd.setCursor(0, 1);
    lcd.print("3.ad/rm 4.key>#");
  }
  else
  {
    lcd.print("5.lista 6.ativo ");
    lcd.setCursor(0, 1);
    lcd.print("<B:voltar A:sair");
  }
}

void deletePage()
{
  lcd.noBlink();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("REMOVER? #=SIM");
  lcd.setCursor(0, 1);
  lcd.print("QUALQUER = NAO");
}

// PENDING HARDWARE / LOGIC
void registerPhoto() {}

// STORAGE MANAGEMENT HELPERS

void setClock()
{
  eraseInput();
  Ds1302::DateTime dt;
  rtc.getDateTime(&dt);
  titlePage("Defina hora:");
}

void eraseInput()
{
  nextIndex = 0;
  inputDigits[0] = '\0';
}

void removeTutor(int indexToRemove)
{
  if (tutors[indexToRemove].active && activeTutors > 0)
  {
    activeTutors --;
  }
  for (byte i = indexToRemove; i < nextTutor-1 ; i++)
  {
    tutors[i] = tutors[i+1];
  }
  nextTutor--;
  tutors[nextTutor].active = false;
  tutors[nextTutor].registration[0] = '\0';
  for (int i = 0; i < MAX_UID; i++)
  {
    tutors[nextTutor].uidByte[i] = 0;
  }
}

void addRegistration()
{
  if (nextIndex != 10)
  {
    titlePage("10 DIGITOS!");
    delay(1500);
    eraseInput();
    currMode = ADMIN_MODE;
    adminPage();
    return;
  }

  for (byte i = 0; i < nextTutor; i++)
  {

    if (strcmp(tutors[i].registration, inputDigits) == 0)
    {
      eraseInput();
      deletePage();
      char key = '\0';
      while (key == '\0')
      {
        key = keypad.getKey();
      }
      if (key == '#')
      {
        removeTutor(i);
        titlePage("REMOVIDO!");
      }
      else
      {
        titlePage("NAO REMOVIDO");
      }
      delay(1500);
      currMode = ADMIN_MODE;
      adminPage();
      return;
    }
  }

  if (nextTutor > MAX_TUTORS)
  {
    eraseInput();
    titlePage("CHEIO");
    delay(1500);
    adminPage();
    return;
  }

  Serial.println(inputDigits);
  strcpy(tutors[nextTutor].registration, inputDigits);
  Serial.println(tutors[nextTutor].registration);
  tutors[nextTutor].active = false;
  eraseInput();

  titlePage("CARTEIRINHA");
  while (!mfrc522.PICC_IsNewCardPresent())
  {
    if (millis() - lastMillis > 60000)
    {
      titlePage("NAO LIDO");
      delay(1500);
      return;
    }
  }
  mfrc522.PICC_ReadCardSerial();
  strcpy(tutors[nextTutor].uidByte, mfrc522.uid.uidByte);

  nextTutor++;

  titlePage("CADASTRADO!");
  delay(1500);

  currMode = 2;
  adminPage();
}

void deleteRegistrations()
{
  for (byte i = 0; i < nextTutor; i++)
  {
    tutors[i].registration[0] = '\0';
    tutors[i].uidByte[0] = '\0';
  }
  nextTutor = 0;
}

byte checkRegistration()
{
  for (byte i = 0; i < nextTutor; i++)
  {
    if (strcmp(tutors[i].registration, inputDigits) == 0)
    {
      return i;
    }
  }
  return NOT_FOUND;
}

byte checkUid()
{
  for (byte i = 0; i < nextTutor; i++)
  {
    if (strcmp(tutors[i].uidByte, mfrc522.uid.uidByte) == 0)
    {
      return i;
    }
  }
  return NOT_FOUND;
}

byte checkPassword()
{
  return strcmp(inputDigits, password) == 0;
}

// CONFIG FUNCTIONS
void mode()
{
  eraseInput();
  switch (currMode)
  {
  case IDLE_MODE:
    currMode = AUTH_MODE;
    titlePage("SENHA:");
    lcd.blink();
    break;
  case ACTIVE_MODE:
    currMode = AUTH_MODE;
    titlePage("SENHA:");
    lcd.blink();
    break;
  default:
    currMode = ACTIVE_MODE;
    defaultPage();
    break;
  }
}

void sleep()
{
  eraseInput();
  currMode = IDLE_MODE;
  defaultPage();
}

// KEYPAD INPUT FUNCTIONS
void cancel()
{
  sleep();
}

void backspace()
{
  if (nextIndex > 0)
  {
    nextIndex--;
    inputDigits[nextIndex] = '\0';

    lcd.setCursor(nextIndex, 1);
    lcd.print(' ');
    lcd.setCursor(nextIndex, 1);
  }
}

void confirm()
{
  switch (currMode)
  {
    case ACTIVE_MODE: // operational
    {
      if (nextIndex != 10) {
        titlePage("10 DIGITOS!");
        return;
      }

      byte currTutor = checkRegistration();

      if (currTutor == NOT_FOUND)
      {
        titlePage("SEM CADASTRO");
        delay(1000);
        titlePage("DOUGLAS?!");
      }
      else
      {
        titlePage("SORRIA");
        registerPhoto();
        delay(2000);

        if (tutors[currTutor].active)
        {
          activeTutors--;
          titlePage("BOM TRABALHO");
        }
        else
        {
          activeTutors++;
          titlePage("BOA MONITORIA");
        }

        tutors[currTutor].active = !tutors[currTutor].active;
      }

      delay(1000);
      defaultPage();
      break;
    }

    case AUTH_MODE: // admin auth
    {
      if (checkPassword())
      {
        currMode = ADMIN_MODE;
        titlePage("BEM VINDO");
        delay(1000);
        adminPageNum = 0;
        adminPage();
      }
      else
      {
        titlePage("SENHA INCORRETA");
        delay(1000);
        defaultPage();
      }
      break;
    }

    case ADMIN_MODE:
    {
      adminPageNum = !adminPageNum;
      adminPage();
      break;
    }

    case REGISTER_MODE: // confirm new registration
    {
      addRegistration();
      break;
    }

    case PASSWORD_SET_MODE:
    {
      if (nextIndex > MIN_PASSWORD && nextIndex < MAX_PASSWORD)
      {
        strcpy(password, inputDigits);
      }
      else
      {
        titlePage("TAMANHO SENHA:");
        lcd.print(MIN_PASSWORD);
        lcd.print(" < SENHA < ");
        lcd.print(MAX_PASSWORD);
      }
      break;
    }

    default:
    {
      defaultPage();
      break;
    }
  }
  
  eraseInput();
  lcd.noBlink();
}

void digit(char key)
{
  switch (currMode)
  {
  case IDLE_MODE:
  case ACTIVE_MODE:
    if (nextIndex < MAX_REGISTRATION)
    {
      if (nextIndex == 0)
      {
        titlePage("MATRICULA:");
        lcd.blink();
      }
      inputDigits[nextIndex] = key;
      nextIndex++;
      inputDigits[nextIndex] = '\0';
      lcd.print(key);
    }
    break;
  
  case AUTH_MODE:
  case PASSWORD_SET_MODE:
    if (nextIndex < MAX_PASSWORD)
    {
      if (nextIndex == 0)
      {
        titlePage("SENHA:");
        lcd.blink();
      }
      inputDigits[nextIndex] = key;
      nextIndex++;
      inputDigits[nextIndex] = '\0';
      lcd.print('*');
    }
    break;

  case ADMIN_MODE:
    switch (key)
    {
    case '1':
      currMode = CLOCK_MODE;
      titlePage("Redefinir hh:mm");
      lcd.blink();
      break;
    case '2':
      deleteRegistrations();
      titlePage("ZERADO!");
      delay(1500);
      adminPage();
      break;
    case '3':
      currMode = REGISTER_MODE;
      titlePage("MATRICULA:");
      lcd.blink();
      break;

    case '4':
      currMode = PASSWORD_SET_MODE;
      titlePage("NOVA SENHA:");
      lcd.blink();
      break;
    case '5':
      listMonitors();
      break;
    case '6':
      listActiveMonitors();
      break;
    default:
      titlePage("INVALIDO");
      break;
    }
    eraseInput();
    break;

  case CLOCK_MODE:
    inputDigits[nextIndex] = key;
    nextIndex++;
    lcd.print(key);
    if (nextIndex == 2)
    {
      lcd.print(":");
    }
    if (nextIndex == 4)
    {
      uint8_t hour = (inputDigits[0] - '0') * 10 + (inputDigits[1] - '0');
      uint8_t minute = (inputDigits[2] - '0') * 10 + (inputDigits[3] - '0');
      Ds1302::DateTime dt;
      rtc.getDateTime(&dt);
      dt.hour = hour;
      dt.minute = minute;
      rtc.setDateTime(&dt);
      sleep();
    }
    break;

  case REGISTER_MODE:
    if (nextIndex < MAX_REGISTRATION)
    {
      inputDigits[nextIndex] = key;
      nextIndex++;
      inputDigits[nextIndex] = '\0';
      lcd.print(key);
    }
    break;

  default:
    eraseInput();
    titlePage("UNKNOWN MODE");
  }
}

void listMonitors()
{
  lcd.noBlink();

  if (nextTutor == 0)
  {
    titlePage("NENHUM CADASTRO");
    delay(1500);
    currMode = ADMIN_MODE;
    adminPage();
    return;
  }
  int i = 0;
  while (i >= 0 && i < nextTutor)
  {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(tutors[i].registration);

    if (nextTutor == 1)
    {
      lcd.setCursor(0, 1);
      lcd.print("unico");
      delay(2000);
      currMode = ADMIN_MODE;
      adminPage();
      return;
    }
    else if (i == 0)
    {
      lcd.setCursor(0, 1);
      lcd.print("atual >#");
    }
    else if (i == nextTutor-1)
    {
      lcd.setCursor(0, 1);
      lcd.print("*< atual");
    }
    else
    {
    lcd.setCursor(0, 1);
    lcd.print("*< atual >#");
    }

    char key = '\0';
    while (key == '\0')
    {
      key = keypad.getKey();
    }
    if (key == '*')
    {
      i--;
    }
    else if (key == '#')
    {
      i++;
    }
    else
    {
      break;
    }
  }
  currMode = ADMIN_MODE;
  adminPage();
  return;
}

void listActiveMonitors()
{
  lcd.noBlink();

  if (activeTutors == 0)
  {
    titlePage("NENHUM ATIVO");
    delay(1500);
    currMode = ADMIN_MODE;
    adminPage();
    return;
  }
  int i = 0;
  bool forward = true;
  while (i >= 0 && i < nextTutor)
  {
    while (i >= 0 && i < nextTutor && !tutors[i].active)
    {
      if (forward)
      {
        i++;
      }
      else
      {
        i--;
      }
    }

    if (i < 0 || i >= nextTutor)
    {
      break;
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(tutors[i].registration);
    lcd.setCursor(0, 1);
    lcd.print("*< atual >#");

    char key = '\0';
    while (key == '\0')
    {
      key = keypad.getKey();
    }

    if (key == '*')
    {
      forward = false;
      i--;
    }
    else if (key == '#')
    {
      forward = true;
      i++;
    }
    else
    {
      break;
    }
  }
  currMode = ADMIN_MODE;
  adminPage();
}

void idCard()
{
  byte currTutor = checkUid();

  if (currTutor != NOT_FOUND)
  {
    if (tutors[currTutor].active)
    {
      activeTutors--;
      titlePage("BOM TRABALHO");
    }
    else
    {
      titlePage("SORRIA");
      registerPhoto();
      delay(2000);

      activeTutors++;
      titlePage("BOA MONITORIA");
    }
    tutors[currTutor].active = !tutors[currTutor].active;
  }
  else
  {
    titlePage("SEM CADASTRO");
  }

  delay(1000);
  sleep();
}

// MAIN CONTROL

void setup()
{
  Serial.begin(9600);

  rtc.init();

  SPI.begin();
  mfrc522.PCD_Init();
  delay(4);

  lcd.begin(16, 2);
  defaultPage();
  lastMillis = millis();
}

void loop()
{
  char key = keypad.getKey();

  if (key)
  {
    if (currMode == IDLE_MODE) {
      currMode = ACTIVE_MODE;
    }
    lastMillis = millis();

    switch (key)
    {
    case 'A':
      mode();
      break;
    case 'B':
      // EMPTY
      break;
    case 'C':
      // EMPTY
      break;
    case 'D':
      cancel();
      break;
    case '*':
      backspace();
      break;
    case '#':
      confirm();
      break;
    default:
      digit(key);
      break;
    }
  }
  else if (currMode == IDLE_MODE)
  {
    if (!mfrc522.PICC_IsNewCardPresent())
    {
      return;
    }
    else if (!mfrc522.PICC_ReadCardSerial())
    {
      return;
    }

    if (currMode == IDLE_MODE) {
      currMode = ACTIVE_MODE;
    }
    lastMillis = millis();

    idCard();
  }
  else if (millis() - lastMillis > 60000)
  {
    sleep();
    defaultPage();
  }
}