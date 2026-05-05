#include <Adafruit_NeoPixel.h>

#define LED_PIN 13
#define NUM_LEDS 144

#define BUTTON_PIN 6
#define POT_PIN A1

// set up neopixel strip constructor - uses GRB instead of RGB
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// LED input from p5
int target = 0;
int brightness = 20;
int handState = 0;
int smoothTarget = 0;

// button mode
int colorMode = 0;
int lastButtonState = HIGH; // not pressed

// potentiometer
int flickerAmount = 50;

// wave offset when handState = 1
int waveOffset = 0;

void setup()
{
  Serial.begin(115200); // more "real-time" with higher baud rate
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // init LED pin
  strip.begin();

  // push current color data from RAM to LED - initially off
  // strip.show();
}

void readSerial()
{
  if (Serial.available())
  {
    // read each line of data
    String data = Serial.readStringUntil('\n');

    // format: "target,brightness,stateVal\n";
    int i1 = data.indexOf(',');
    int i2 = data.indexOf(',', i1 + 1);
    if (i1 == -1 || i2 == -1)
    {
      return; // skip bad data
    }

    // target = data.substring(0, i1).toInt();
    int newTarget = data.substring(0, i1).toInt();
    smoothTarget = (smoothTarget * 3 + newTarget) / 4;
    target = smoothTarget;

    brightness = data.substring(i1 + 1, i2).toInt();
    handState = data.substring(i2 + 1).toInt();
  }
}

void readButton()
{
  int currentState = digitalRead(BUTTON_PIN);

  // on button press, switch between regular warm color to random color
  if (lastButtonState == HIGH && currentState == LOW)
  {
    colorMode = !colorMode;
    delay(200);
  }

  lastButtonState = currentState;
}

void readPot()
{
  int val = analogRead(POT_PIN);

  // map potentiometer range from 0-1023 to 10-150 (default is 50)
  flickerAmount = map(val, 0, 1023, 10, 150);
}

void renderFireflies()
{
  // strip.clear();

  // advance wave each frame
  ++waveOffset;

  for (int i = 0; i < NUM_LEDS; i++)
  {
    int r, g, b;
    float glow, flicker, finalBrightness;
    int localFlicker = flickerAmount;

    // open hand -> wave effect
    if (handState == 1)
    {
      int waveCenter = waveOffset % NUM_LEDS;
      int dist = abs(i - waveCenter);
      int wrapDist = NUM_LEDS - dist;
      dist = min(dist, wrapDist);
      glow = max(0, 255 - dist * 10);
      localFlicker /= 2; // reduce flickering in wave mode
    }
    else
    {
      // closed hand -> moving firefly
      int width = 16; // size of glowing region
      int start = target - width / 2;
      int stop = target + width / 2;

      if (i >= start && i <= stop)
      {
        glow = sin(mapf(i, start, stop, 0, PI)) * 255;
      }
      else
      {
        glow = 0;
      }
    }

    flicker = random(0, localFlicker); // to create firefly flickering effect
    finalBrightness = (glow + flicker) / 2;
    finalBrightness = finalBrightness * brightness / 255;

    if (colorMode == 0)
    {
      // warm fireflies color
      r = finalBrightness;
      g = finalBrightness / 3;
      b = 0;
    }
    else
    {
      // random colors
      r = random(0, finalBrightness);
      g = random(0, finalBrightness);
      b = random(0, finalBrightness);
    }

    // strip will convert RGB to GRB
    strip.setPixelColor(i, strip.Color(r, g, b));
  }

  // push current color data from RAM to LED
  strip.show();
  // delay(20); // could cause unsmooth
}

void loop()
{
  readSerial();
  readButton();
  readPot();
  renderFireflies();
}

float mapf(float x, float in_min, float in_max, float out_min, float out_max)
{
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}