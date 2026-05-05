let video;
let handpose;
let hands = [];

let smoothX = 0;
let smoothY = 0;

let x = 0;
let y = 0;

let handState = "none"; // "open" or "closed"

// for Arduino
let port;

function setup() {
  createCanvas(640, 480);
  frameRate(30);
  video = createCapture(VIDEO);
  video.size(width, height);
  video.hide();

  handpose = ml5.handpose(video, () => {
    console.log("Model loaded");
  });

  handpose.on("predict", results => {
    hands = results;
  });

  // use when ready to connect Arduino
  port = createSerial();
  connectBtn = createButton("Connect to Arduino");
  connectBtn.mousePressed(connectBtnClick);
  
  // in setup, we can open ports we have used previously
  // without user interaction
  let usedPorts = usedSerialPorts();
  if (usedPorts.length > 0) {
    port.open(usedPorts[0], 115200);
    connectBtn.html("Disconnect");
    //connectBtn.hide();
  }
}

function draw() {
  background(0);

  // Mirror video
  push();
  translate(width, 0);
  scale(-1, 1);
  image(video, 0, 0, width, height);
  pop();

  if (hands.length > 0) {
    let hand = hands[0];
    let finger = hand.landmarks[8]; // tip of index finger

    // smooth the movement
    smoothX = lerp(smoothX, finger[0], 0.1);
    smoothY = lerp(smoothY, finger[1], 0.1);

    // Flip x to match mirrored video
    x = width - smoothX;
    y = smoothY;

    // hand state
    let thumb = hand.annotations.thumb[3];
    let pinky = hand.annotations.pinky[3];

    let tx = width - thumb[0];
    let ty = thumb[1];

    let px = width - pinky[0];
    let py = pinky[1];

    let d = dist(tx, ty, px, py);

    if (d > 100) {
      handState = "open";
    } else {
      handState = "closed";
    }

    fill(0, 255, 0);
    circle(x, y, 20);

    fill(255);
    textSize(16);
    text(handState, x + 10, y);
  }

  // normalize
  let nx = int(map(x, 0, width, 0, 144));   // map to 144 LEDs on strip
  let ny = int(map(height - y, 0, height, 0, 200));  // brightness - 220 max to avoid maxxing LED

  let stateVal = handState === "open" ? 1 : 0;
  let data = nx + "," + ny + "," + + stateVal + "\n";
  // send over bits instead of a string

  // send every 2 frames (prevents overload)
  if (frameCount % 3 === 0) {
    // use when Arduino connected
    port.write(data);
    // console.log(data); // debug output
  }
}

function connectBtnClick() {
  if (connectBtn.html() != "Disconnect") {
    port.open("Arduino", 115200);
    connectBtn.html("Disconnect");
    //connectBtn.hide();
  } else {
    port.close();
    connectBtn.html("Connect to Arduino");
  }
}