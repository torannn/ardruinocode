/*
  Musical Proximity Sensor (Conductor Mode with Hold-to-Stop)
  
  This sketch uses an HC-SR-04 ultrasonic sensor to act like a conductor's
  baton with three key features:
  1. A quick wave ("tap") advances to the next note, which then sustains.
  2. A tiny pause is added between consecutive identical notes for clarity.
  3. Holding your hand in front of the sensor for 5 seconds stops the music.
  
  Wiring:
  - HC-SR04 Sensor:
    - VCC -> 5V
    - GND -> GND
    - Trig -> Pin 7
    - Echo -> Pin 8
  - Speaker:
    - One wire -> GND
    - Other wire -> Pin 6
*/

// --- Note Definitions ---
#define NOTE_A3  220
#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_AS4 466 // A#4
#define NOTE_C5  523
#define NOTE_D5  587
#define REST      0  // A rest (silence)

// --- Pin Definitions ---
const int trigPin = 7;
const int echoPin = 8;
const int speakerPin = 6;

// --- Global Variables ---
int currentNote = 0;
const int songLength = 73; 

// --- State Control Variables ---
bool objectPreviouslyDetected = false; // Was an object seen in the last loop?
bool isMusicPlaying = false;           // Tracks if a note should be sustaining

// --- Song ---
int newSongMelody[songLength] = {
  NOTE_C4, NOTE_D4, NOTE_C4, NOTE_F4, NOTE_F4, 
  NOTE_G4, NOTE_F4, NOTE_A4, NOTE_A4, 
  NOTE_G4, NOTE_F4, NOTE_D4, NOTE_F4, NOTE_F4, NOTE_D4, NOTE_C4, NOTE_A3, NOTE_C4,
  NOTE_F4, NOTE_G4, NOTE_A4, NOTE_A4, NOTE_A4, NOTE_G4, NOTE_F4, NOTE_C5,
  NOTE_A4, NOTE_F4, NOTE_G4, NOTE_G4, NOTE_A4, NOTE_E4, NOTE_C4, NOTE_F4,
  NOTE_A4, NOTE_AS4, NOTE_C5, NOTE_C5, NOTE_D5, NOTE_C5, NOTE_A4, NOTE_A4, NOTE_G4, NOTE_F4, NOTE_C4,
  NOTE_E4, NOTE_E4, NOTE_G4, NOTE_F4,
  NOTE_A4, NOTE_AS4, NOTE_C5, NOTE_C5, NOTE_D5, NOTE_C5, NOTE_A4, NOTE_A4, NOTE_G4, NOTE_F4, NOTE_F4, NOTE_C4, NOTE_C5, NOTE_A4,
  NOTE_F4, NOTE_D5, NOTE_AS4, NOTE_A4, NOTE_G4, NOTE_C4, NOTE_G4, NOTE_G4, NOTE_A4, NOTE_F4
};

// Note durations are not used, but the array is kept for structure.
int newSongDurations[songLength] = {
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4
};

void setup() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(speakerPin, OUTPUT);
  Serial.begin(9600); // For debugging
}

// Helper function to measure distance
long measureDistance() {
  noTone(speakerPin); // Stop tone briefly to prevent timer conflicts
  long duration;
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  duration = pulseIn(echoPin, HIGH, 50000); // Added a timeout for stability
  return duration * 0.034 / 2;
}

void loop() {
  long distance = measureDistance();
  bool objectCurrentlyDetected = (distance < 15 && distance > 0);
  
  // The "cue" is when the hand *first* enters the range.
  if (objectCurrentlyDetected && !objectPreviouslyDetected) {
    long eventStartTime = millis();
    bool isLongHold = false;
    
    // Check for 5 seconds to determine if it's a long hold or a tap.
    while (millis() - eventStartTime < 5000) {
      if (measureDistance() > 15) { // Check if the hand was removed
        isLongHold = false;
        break; 
      }
      isLongHold = true;
      delay(50);
    }

    if (isLongHold) {
      // It was a long hold: STOP the music
      isMusicPlaying = false;
      currentNote = 0; // Reset the song
    } else {
      // It was a quick tap: PLAY the next note
      isMusicPlaying = true;
      
      // Conditional Pause for same-frequency notes
      if (currentNote > 0 && newSongMelody[currentNote] == newSongMelody[currentNote - 1]) {
        delay(30); // Pause is just a delay, noTone() was already called
      }
      
      // Advance to the next note for the next cue
      currentNote++;
      if (currentNote >= songLength) {
        currentNote = 0;
      }
    }
  }
  
  // At the end of every loop, sustain the note if music should be playing
  if (isMusicPlaying) {
    int noteToPlayIndex = (currentNote == 0) ? songLength - 1 : currentNote - 1;
    tone(speakerPin, newSongMelody[noteToPlayIndex]);
  }
  
  // Remember the sensor's state for the next loop.
  objectPreviouslyDetected = objectCurrentlyDetected;
  
  // A small delay to keep the main loop stable.
  delay(50);
}

