document.addEventListener("DOMContentLoaded", () => {
  const messagesDiv = document.getElementById("messages");
  const messageInput = document.getElementById("messageInput");
  const sendButton = document.getElementById("sendButton");

  let lastMessage = "";

  function getTime() {
    return new Date().toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" });
  }

  function addMessage(text, type) {
    const group = document.createElement("div");
    group.className = `message-group ${type}`;

    const msg = document.createElement("div");
    msg.className = `message ${type}`;
    msg.innerHTML = `
      <span>${text}</span>
      <div class="message-time">${getTime()}</div>
    `;

    group.appendChild(msg);
    messagesDiv.appendChild(group);
    messagesDiv.scrollTop = messagesDiv.scrollHeight;
  }

  window.sendMessage = async function () {
    const text = messageInput.value.trim();
    if (!text) return;

    addMessage(text, "sent");
    messageInput.value = "";
    sendButton.disabled = true;

    await fetch("/send", {
      method: "POST",
      headers: { "Content-Type": "application/x-www-form-urlencoded" },
      body: "msg=" + encodeURIComponent(text)
    });
  };

  setInterval(async () => {
    const res = await fetch("/recv");
    const msg = await res.text();

    if (msg && msg !== lastMessage) {
      lastMessage = msg;
      addMessage(msg, "received");
    }
  }, 400);

  messageInput.addEventListener("input", () => {
    sendButton.disabled = !messageInput.value.trim();
  });
});
