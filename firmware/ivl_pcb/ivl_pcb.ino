// IVL2-7/5 clock, PCB version: Arduino Nano + DS3231 + 2 x ULN2803A.
// Часы на ИВЛ2-7/5, версия для печатной платы: Arduino Nano + DS3231 + 2 × ULN2803A.
// The pin map matches hardware/pcb/IVL2-7-5.lay6.
// Карта пинов соответствует hardware/pcb/IVL2-7-5.lay6.

#include <Wire.h>
#include <RTClib.h>

// Кнопка (одна). Пин должен совпадать с тем, куда она реально подключена.
// Single button. The pin must match where the button is actually wired.
#define BTN_PLUS  3

// Сегменты + объединённая точка (выводы 3 и 9 индикатора запараллелены)
// через ULN2803A #1, резисторы 10к на шину +24...27В.
// Плата разведена в обратном порядке (D13→IN1 ... D6→IN8), поэтому
// назначения пинов ниже подобраны под IN1→OUT1→A, IN2→OUT2→B и т.д.
// Segments plus the joined dot (lamp pins 3 and 9 are tied together)
// through ULN2803A #1, 10k resistors to the +24...27 V rail.
// The board routes the pins in reverse order (D13->IN1 ... D6->IN8), so
// the pin assignments below follow IN1->OUT1->A, IN2->OUT2->B and so on.
#define SEG_A 13
#define SEG_B 12
#define SEG_C 11
#define SEG_D 10
#define SEG_E 9
#define SEG_F 8
#define SEG_G 7
#define SEG_DOT 6

// Сетки разрядов через ULN2803A #2, резисторы 10к на шину +24...27В.
// Плата: D2→IN1, A0→IN2, A1→IN3, A2→IN4, A3→IN5.
// Digit grids through ULN2803A #2, 10k resistors to the +24...27 V rail.
// Board: D2->IN1, A0->IN2, A1->IN3, A2->IN4, A3->IN5.
#define GRID1 2   // разряд 1 / digit 1
#define GRID2 A0  // разряд 2 / digit 2
#define GRID3 A1  // разряд 3: только двоеточие (подтверждено тестом) / digit 3: colon only (confirmed by a test)
#define GRID4 A2  // разряд 4 / digit 4
#define GRID5 A3  // разряд 5 / digit 5

const int segPins[7]  = {SEG_A, SEG_B, SEG_C, SEG_D, SEG_E, SEG_F, SEG_G};
const int gridPins[5] = {GRID1, GRID2, GRID3, GRID4, GRID5};

// Стандартные 7-сегментные маски (бит0=A ... бит6=G)
// Standard 7-segment masks (bit0=A ... bit6=G)
const byte digitPatterns[10] = {
  0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

// Модуль DS3231.
// DS3231 module.
RTC_DS3231 rtc;

// Настройки кнопки
// Button settings
const unsigned long DEBOUNCE_MS = 40;
const unsigned long CLICK_MAX_MS = 300;     // короче — клик, дольше (не отпуская) — удержание / shorter is a click, longer while held is a hold
const unsigned long DOUBLE_CLICK_MS = 400;  // макс. пауза между двумя быстрыми кликами / max gap between two quick clicks
const unsigned long ARM_TIMEOUT_MS = 2000;  // взведённый режим "назад" сбрасывается, если нет 3-го нажатия / armed backward mode resets if no third press follows
const unsigned long REPEAT_SLOW_MS = 250;
const unsigned long REPEAT_FAST_MS = 100;
const unsigned long FAST_AFTER_MS = 3000;

struct Button {
  byte pin;
  bool stableState;
  bool lastReading;
  unsigned long changedAt;

  unsigned long pressStartMs;
  bool isHolding;
  bool holdIsDecrement;
  unsigned long holdStartMs;
  unsigned long repeatAt;

  int clickCount;
  unsigned long lastClickMs;
  bool decrementArmed;
};

Button minuteButton = {BTN_PLUS, HIGH, HIGH, 0, 0, false, false, 0, 0, 0, 0, false};

// Мультиплексирование: 5 слотов по 2мс = полный цикл 10мс (100Гц)
// Multiplexing: 5 slots of 2 ms = 10 ms full cycle (100 Hz)
int currentSlot = 0;
unsigned long lastMuxMicros = 0;
const unsigned long MUX_INTERVAL_US = 2000;

void changeMinutes(int delta) {
  DateTime now = rtc.now();

  int totalMinutes = now.hour() * 60 + now.minute() + delta;

  if (totalMinutes < 0) totalMinutes += 1440;
  if (totalMinutes >= 1440) totalMinutes -= 1440;

  rtc.adjust(DateTime(
    now.year(),
    now.month(),
    now.day(),
    totalMinutes / 60,
    totalMinutes % 60,
    0
  ));
}

// Одна кнопка:
// One button:
// - одиночный клик, или сразу удержание = время вперёд (+1 мин; удержание — автоповтор с ускорением)
// - single click, or an immediate hold = time forward (+1 min; a hold auto-repeats and speeds up)
// - два быстрых клика, затем третье нажатие (клик или удержание) = время назад (-1 мин)
// - two quick clicks, then a third press (click or hold) = time backward (-1 min)
void updateMinuteButton(Button &btn) {
  bool reading = digitalRead(btn.pin);
  unsigned long nowMs = millis();

  if (reading != btn.lastReading) {
    btn.changedAt = nowMs;
    btn.lastReading = reading;
  }

  if ((nowMs - btn.changedAt >= DEBOUNCE_MS) &&
      (reading != btn.stableState)) {

    btn.stableState = reading;

    if (btn.stableState == LOW) {
      // нажатие началось
      // press started
      btn.pressStartMs = nowMs;
      btn.isHolding = false;
    } else {
      // отпускание
      // release
      if (btn.isHolding) {
        btn.clickCount = 0;
        btn.decrementArmed = false;
      } else if (btn.decrementArmed) {
        // короткий третий клик во взведённом состоянии — один шаг назад
        // short third click in the armed state: one step back
        changeMinutes(-1);
        btn.clickCount = 0;
        btn.decrementArmed = false;
      } else if (btn.clickCount == 1 && (nowMs - btn.lastClickMs) <= DOUBLE_CLICK_MS) {
        // второй быстрый клик — взводим режим "назад", ждём третье нажатие
        // second quick click: arm backward mode, wait for the third press
        btn.clickCount = 2;
        btn.decrementArmed = true;
        btn.lastClickMs = nowMs;
      } else {
        // первый клик — ждём, не последует ли второй
        // first click: wait to see whether a second one follows
        btn.clickCount = 1;
        btn.lastClickMs = nowMs;
      }
    }
  }

  // Кнопка удерживается достаточно долго — переходим в режим удержания
  // held long enough: switch to hold mode
  if (btn.stableState == LOW && !btn.isHolding &&
      (nowMs - btn.pressStartMs >= CLICK_MAX_MS)) {

    btn.isHolding = true;
    btn.holdIsDecrement = btn.decrementArmed;
    btn.decrementArmed = false;
    btn.clickCount = 0;

    changeMinutes(btn.holdIsDecrement ? -1 : +1);
    btn.holdStartMs = nowMs;
    btn.repeatAt = nowMs + REPEAT_SLOW_MS;
  }

  // Автоповтор во время удержания
  // Auto-repeat while held
  if (btn.stableState == LOW && btn.isHolding && nowMs >= btn.repeatAt) {
    changeMinutes(btn.holdIsDecrement ? -1 : +1);

    unsigned long heldMs = nowMs - btn.holdStartMs;

    if (heldMs >= FAST_AFTER_MS) {
      btn.repeatAt = nowMs + REPEAT_FAST_MS;
    } else {
      btn.repeatAt = nowMs + REPEAT_SLOW_MS;
    }
  }

  // Одиночный клик, второй так и не пришёл — засчитываем шаг вперёд
  // Single click and no second one came: count one step forward
  if (btn.clickCount == 1 && !btn.decrementArmed && btn.stableState == HIGH &&
      (nowMs - btn.lastClickMs) > DOUBLE_CLICK_MS) {
    changeMinutes(+1);
    btn.clickCount = 0;
  }

  // Взведённый режим "назад" истёк без третьего нажатия — отмена
  // Armed backward mode expired without a third press: cancel
  if (btn.decrementArmed && btn.stableState == HIGH &&
      (nowMs - btn.lastClickMs) > ARM_TIMEOUT_MS) {
    btn.decrementArmed = false;
    btn.clickCount = 0;
  }
}

// Логика ULN2803A инвертирована: LOW на входе = канал закрыт = линия
// ULN2803A logic is inverted: LOW at the input = channel off = the line is
// подтянута резистором к +24В (ВКЛ). HIGH = канал открыт = линия
// pulled up to the rail by its resistor (ON). HIGH = channel on = the line is
// притянута к GND (ВЫКЛ).
// pulled to GND (OFF).
void setSegments(int value) {
  byte pattern = (value >= 0 && value <= 9) ? digitPatterns[value] : 0x00;
  for (int i = 0; i < 7; i++) {
    bool on = pattern & (1 << i);
    digitalWrite(segPins[i], on ? LOW : HIGH);
  }
}

void setDot(bool on) {
  digitalWrite(SEG_DOT, on ? LOW : HIGH);
}

void blankGrids() {
  for (int i = 0; i < 5; i++) {
    digitalWrite(gridPins[i], HIGH);
  }
}

// Гасим все сетки перед сменой цифры/разряда, чтобы не засветить соседние
// Blank all grids before switching digits so the neighbours do not light up
void showSlot(int slot, int value, bool dot) {
  blankGrids();
  setSegments(value);
  setDot(dot);
  digitalWrite(gridPins[slot], LOW);
}

void updateDisplay(int digits[4], bool colonOn) {
  unsigned long nowUs = micros();
  if (nowUs - lastMuxMicros < MUX_INTERVAL_US) return;
  lastMuxMicros = nowUs;

  // Физический порядок разрядов на лампе зеркальный относительно нумерации
  // The lamp's physical digit order is mirrored relative to the grid numbering,
  // Разряд1..5, поэтому digits[] назначаются в обратном порядке.
  // so digits[] are assigned in reverse order.
  switch (currentSlot) {
    case 0: showSlot(0, digits[3], false); break;
    case 1: showSlot(1, digits[2], false); break;
    case 2:
      // Точка (SEG_DOT) всегда включена; мигание двоеточия — включением
      // The dot (SEG_DOT) stays on; the colon blinks by switching GRID3
      // сетки GRID3 (ULN2803A #2, отдельная микросхема и канал).
      // on and off (ULN2803A #2, a separate chip and channel).
      if (colonOn) {
        showSlot(2, -1, true);
      } else {
        blankGrids();
      }
      break;
    case 3: showSlot(3, digits[1], false); break;
    case 4: showSlot(4, digits[0], false); break;
  }
  currentSlot = (currentSlot + 1) % 5;
}

void setup() {
  pinMode(BTN_PLUS, INPUT_PULLUP);

  for (int i = 0; i < 7; i++) {
    pinMode(segPins[i], OUTPUT);
    digitalWrite(segPins[i], HIGH);
  }
  pinMode(SEG_DOT, OUTPUT);
  digitalWrite(SEG_DOT, HIGH);

  for (int i = 0; i < 5; i++) {
    pinMode(gridPins[i], OUTPUT);
    digitalWrite(gridPins[i], HIGH);
  }

  if (!rtc.begin()) {
    while (true) {
      delay(10);
    }
  }

  // Устанавливает время компиляции, только если DS3231 потерял его
  // из-за полной потери питания/батарейки (lostPower()). Обычное
  // включение/выключение питания Arduino на это не влияет.
  // Sets the compile time only if the DS3231 lost it after a full loss
  // of power and battery (lostPower()). An ordinary power cycle of the
  // Arduino does not affect this.
  if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

void loop() {
  updateMinuteButton(minuteButton);

  // RTC читается по I2C редко (5 раз в секунду), а не на каждой итерации —
  // The RTC is read over I2C rarely (5 times a second), not on every pass:
  // I2C-транзакция медленная и не должна мешать частому мультиплексированию.
  // an I2C transaction is slow and must not disturb the fast multiplexing.
  static int digits[4] = {0, 0, 0, 0};
  static bool colonOn = false;
  static unsigned long lastRtcReadMs = 0;

  unsigned long nowMs = millis();
  if (nowMs - lastRtcReadMs >= 200) {
    lastRtcReadMs = nowMs;

    DateTime now = rtc.now();
    digits[0] = now.hour() / 10;
    digits[1] = now.hour() % 10;
    digits[2] = now.minute() / 10;
    digits[3] = now.minute() % 10;
    colonOn = (now.second() % 2 == 0);
  }

  updateDisplay(digits, colonOn);
}
