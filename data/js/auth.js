function login() {
  const macInput = document.getElementById('mac');
  const passwordInput = document.getElementById('password');

  const mac = macInput.value.trim();
  const password = passwordInput.value;

  if (!mac || !password) {
    alert("Preencha todos os campos");
    return;
  }

  localStorage.setItem('offgrid_chat_user', JSON.stringify({
    mac,
    loggedIn: true,
    time: Date.now()
  }));

  window.location.href = "chat.html";
}
