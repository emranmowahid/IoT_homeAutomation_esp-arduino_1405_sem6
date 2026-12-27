const cards = document.querySelectorAll(".card");

cards.forEach(card => {
  const num = card.querySelector(".num");
  const add = card.querySelector(".add");
  const minus = card.querySelector(".minus");

  add.addEventListener("click", () => {
    let value = parseInt(num.value);

    if (value < 10) {
      num.value = value + 1;
    }
  });

  minus.addEventListener("click", () => {
    let value = parseInt(num.value);

    if (value > 1) {
      num.value = value - 1;
    }
  });
});

document.querySelectorAll(".toggle").forEach(toggle => {
    toggle.addEventListener("change", function() {
        let device = this.dataset.device;
        let state = this.checked ? 1 : 0;
        let num = this.closest(".card").querySelector(".num").value;
        console.log(`Device: ${device}, State: ${state}, Num: ${num}`);

        fetch(`/control?device=${device}&state=${state}&num=${num}`)
        .then(response => response.text())
        .then(data => {console.log(data); })
        .catch(error => {console.error("connection failed: ", error) } )
    } )
} )

function updateDevices() {
    fetch("/status")
        .then(response => response.json())
        .then(devices => {
            document.querySelectorAll(".toggle").forEach(toggle => {
                const device = toggle.dataset.device;
                if (devices.hasOwnProperty(device)) {
                    toggle.checked = devices[device] == 1;
                }
            });
        })
        .catch(error => console.error("Connection failed:", error));
}

function checkConnection() { 
    fetch("/status", {cache: "no-store"})
    .then
}

updateDevices();
setInterval(updateDevices, 5000);

let wasConnected = true;

function checkConnection() {
    fetch("/status", {
        cache: "no-store"
    })
    .then(response => {
        if (!response.ok) {
            throw new Error("Server unavailable");
        }

        // Connection is available
        if (!wasConnected) {
            // Connection came back
            location.reload();
        }

        wasConnected = true;
    })
    .catch(() => {

        // Connection is lost
        if (wasConnected) {
            wasConnected = false;

            // Reload once when connection is lost
            location.reload();
        }
    });
}

// Check immediately
checkConnection();

// Check every 5 seconds
setInterval(checkConnection, 5000);
