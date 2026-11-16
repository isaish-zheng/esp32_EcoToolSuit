/**
 * Get cookie value by name
 * @param {string} name - Cookie name
 * @returns {string|undefined} Cookie value or undefined
 */
function getCookie(name) {
  const prefix = encodeURIComponent(name) + "=";
  const found = document.cookie.split("; ").find((c) => c.startsWith(prefix));
  return found ? decodeURIComponent(found.substring(prefix.length)) : null;
}

/**
 * Set a cookie
 * @param {string} name - Cookie name
 * @param {string} value - Cookie value
 * @param {number} maxAge - Max age in seconds
 */
function setCookie(name, value, maxAge) {
  if (!name || /[=;,\s]/.test(name)) {
    console.warn("setCookie: 非法 cookie 名", name);
    return false;
  }
  let cookie = encodeURIComponent(name) + "=" + encodeURIComponent(value ?? "") + "; path=/";
  if (typeof maxAge === "number" && Number.isFinite(maxAge)) {
    cookie += "; max-age=" + Math.floor(maxAge);
  }
  cookie += "; SameSite=Lax";
  document.cookie = cookie;
  return true;
}

/**
 * Delete a cookie
 * @param {string} name - Cookie name
 */
function deleteCookie(name) {
  setCookie(name, "", 0);
}

/**
 * Check invalid characters for SSID
 */
function hasInvalidSsidChars(str) {
  return /[^a-zA-Z0-9\-_\.]/.test(str);
}

/**
 * Check invalid characters for password
 */
function hasInvalidPasswordChars(str) {
  return /[^a-zA-Z0-9\-_\.]/.test(str);
}

/**
 * Validate all inputs and update submit button
 */
function validateAllInputs() {
  const apChecked = apRadio.checked || apstaRadio.checked;
  const staChecked = staRadio.checked || apstaRadio.checked;

  const apSsid = document.getElementById("apssid");
  const apSsidError = document.getElementById("apssidError");
  const apPassword = document.getElementById("appassword");
  const apPasswordError = document.getElementById("appasswordError");

  const staSsid = document.getElementById("stassid");
  const staSsidError = document.getElementById("stassidError");
  const staPassword = document.getElementById("stapassword");
  const staPasswordError = document.getElementById("stapasswordError");

  const apSsidValue = apSsid.value.trim();
  const apPasswordValue = apPassword.value.trim();
  const staSsidValue = staSsid.value.trim();
  const staPasswordValue = staPassword.value.trim();
  let allValid = true;

  if (apChecked) {
    if (apSsidValue === "") {
      apSsidError.textContent = "请输入热点名称";
    } else if (hasInvalidSsidChars(apSsidValue)) {
      apSsidError.textContent = "热点名称只能包含字母、数字、-、_、.";
    } else if (apSsidValue.length >= 32) {
      apSsidError.textContent = "热点名称不能超过31个字符";
    } else {
      apSsidError.textContent = "";
      apSsid.classList.remove("error-input");
    }
    if (apSsidError.textContent.length > 0) {
      apSsid.classList.add("error-input");
      allValid = false;
    }

    if (apPasswordValue !== "" && apPasswordValue.length < 8) {
      apPasswordError.textContent = "热点密码至少8个字符";
    } else if (apPasswordValue !== "" && hasInvalidPasswordChars(apPasswordValue)) {
      apPasswordError.textContent = "热点密码只能包含字母、数字、-、_、.";
    } else if (apPasswordValue.length >= 32) {
      apPasswordError.textContent = "热点密码不能超过31个字符";
    } else {
      apPasswordError.textContent = "";
      apPassword.classList.remove("error-input");
    }
    if (apPasswordError.textContent.length > 0) {
      apPassword.classList.add("error-input");
      allValid = false;
    }
  } else {
    if (apSsidError) apSsidError.textContent = "";
    if (apPasswordError) apPasswordError.textContent = "";
    if (apSsid) apSsid.classList.remove("error-input");
    if (apPassword) apPassword.classList.remove("error-input");
  }

  if (staChecked) {
    if (staSsidValue === "") {
      staSsidError.textContent = "请输入无线名称";
    } else if (hasInvalidSsidChars(staSsidValue)) {
      staSsidError.textContent = "无线名称只能包含字母、数字、-、_、.";
    } else if (staSsidValue.length >= 32) {
      staSsidError.textContent = "无线名称不能超过31个字符";
    } else {
      staSsidError.textContent = "";
      staSsid.classList.remove("error-input");
    }
    if (staSsidError.textContent.length > 0) {
      staSsid.classList.add("error-input");
      allValid = false;
    }

    if (staPasswordValue !== "" && staPasswordValue.length < 8) {
      staPasswordError.textContent = "无线密码至少8个字符";
    } else if (staPasswordValue !== "" && hasInvalidPasswordChars(staPasswordValue)) {
      staPasswordError.textContent = "无线密码只能包含字母、数字、-、_、.";
    } else if (staPasswordValue.length >= 32) {
      staPasswordError.textContent = "无线密码不能超过31个字符";
    } else {
      staPasswordError.textContent = "";
      staPassword.classList.remove("error-input");
    }
    if (staPasswordError.textContent.length > 0) {
      staPassword.classList.add("error-input");
      allValid = false;
    }
  } else {
    if (staSsidError) staSsidError.textContent = "";
    if (staPasswordError) staPasswordError.textContent = "";
    if (staSsid) staSsid.classList.remove("error-input");
    if (staPassword) staPassword.classList.remove("error-input");
  }

  const submitBtn = document.getElementById("settingsSubmitBtn");
  submitBtn.disabled = !allValid;
}

/**
 * Show the restart countdown
 * @param {number} countdown - The countdown number
 */
function showRestartCountdown(countdown) {
  const form = document.getElementById("wifiForm");
  const controlSection = form.closest(".control-section");

  // Create countdown container
  const countdownContainer = document.createElement("div");
  countdownContainer.id = "countdownContainer";
  countdownContainer.style.cssText = `
        text-align: center;
        padding: 20px 0;
    `;

  countdownContainer.innerHTML = `
        <div style="font-size:1.2rem;color:#4caf50;margin-bottom:12px;">
            ✅ ${"设置成功，请重新连接！"}
        </div>
        <div style="font-size:1rem;color:#aaa;">
            诊断仪将在 <span id="countdownNumber" style="color:#4fc3f7;font-size:1.5rem;font-weight:bold;">${countdown}</span> 秒后重启
        </div>
        <div style="margin-top:16px;">
            <a href="/" style="color:#4fc3f7;text-decoration:underline;">立即跳转到主页</a>
        </div>
    `;

  // Insert the countdown container
  controlSection.appendChild(countdownContainer);

  // Hide the form
  form.style.display = "none";

  // Refresh the countdown
  const timer = setInterval(function () {
    countdown--;
    const numberSpan = document.getElementById("countdownNumber");
    if (numberSpan) {
      numberSpan.textContent = countdown;
    }

    if (countdown <= 0) {
      clearInterval(timer);
      window.location.href = "/";
    }
  }, 1000);
}

// DOM
let apRadio = null;
let staRadio = null;
let apstaRadio = null;
let apFields = null;
let staFields = null;
let form = null;
let autoResetMscCheckbox = null;

// Initialize the page
document.addEventListener("DOMContentLoaded", function () {
  // DOM elements
  apRadio = document.getElementById("ap");
  staRadio = document.getElementById("sta");
  apstaRadio = document.getElementById("apsta");
  apFields = document.getElementById("apFields");
  staFields = document.getElementById("staFields");
  form = document.getElementById("wifiForm");
  autoResetMscCheckbox = document.getElementById("autoResetMsc");
  showSystemFileCheckbox = document.getElementById("showSystemFile");

  // Load cookies for the first time to update the checkbox status
  const autoResetValue = getCookie("cookie_ets_auto_reset_msc");
  autoResetMscCheckbox.checked = autoResetValue === "true";
  autoResetMscCheckbox.addEventListener("change", function () {
    if (autoResetMscCheckbox.checked) {
      setCookie("cookie_ets_auto_reset_msc", "true", 180 * 24 * 60 * 60);
    } else {
      deleteCookie("cookie_ets_auto_reset_msc");
    }
  });

  const showSystemValue = getCookie("cookie_ets_show_system_file");
  showSystemFileCheckbox.checked = showSystemValue === "true";
  showSystemFileCheckbox.addEventListener("change", function () {
    if (showSystemFileCheckbox.checked) {
      setCookie("cookie_ets_show_system_file", "true", 180 * 24 * 60 * 60);
    } else {
      deleteCookie("cookie_ets_show_system_file");
    }
  });

  document.querySelectorAll("#apssid, #appassword, #stassid, #stapassword").forEach(function (input) {
    input.addEventListener("input", validateAllInputs);
    input.addEventListener("blur", validateAllInputs);
  });

  // 控制密码切换按钮在输入框为空时隐藏
  document.querySelectorAll("#appassword, #stapassword").forEach(function (input) {
    function toggleButtonVisibility() {
      const container = input.parentElement;
      const btn = container ? container.querySelector(".toggle-password") : null;
      if (btn) {
        if (input.value.trim() === "") {
          btn.style.display = "none";
        } else {
          btn.style.display = "flex";
        }
      }
    }
    input.addEventListener("input", toggleButtonVisibility);
    input.addEventListener("blur", toggleButtonVisibility);
    // Check visibility on page load
    toggleButtonVisibility();
  });

  // Password show/hide toggle
  document.querySelectorAll(".toggle-password").forEach(function (btn) {
    btn.addEventListener("click", function () {
      const targetId = this.dataset.target;
      const input = document.getElementById(targetId);
      if (input) {
        if (input.type === "password") {
          input.type = "text";
          this.textContent = "🙈";
          this.classList.add("showing");
        } else {
          input.type = "password";
          this.textContent = "👁️";
          this.classList.remove("showing");
        }
        // Trigger input event to update validation
        input.dispatchEvent(new Event("input"));
      }
    });
  });

  // Wi-Fi mode select
  document.querySelectorAll('input[name="wifimode"]').forEach(function (radio) {
    radio.addEventListener("change", function () {
      if (apRadio.checked) {
        apFields.classList.remove("hidden");
        staFields.classList.add("hidden");
      } else if (staRadio.checked) {
        apFields.classList.add("hidden");
        staFields.classList.remove("hidden");
      } else if (apstaRadio.checked) {
        apFields.classList.remove("hidden");
        staFields.classList.remove("hidden");
      }
      validateAllInputs();
    });
  });

  //  Wi-Fi form submit
  form.addEventListener("submit", function (e) {
    e.preventDefault();

    const apChecked = apRadio.checked || apstaRadio.checked;
    const staChecked = staRadio.checked || apstaRadio.checked;

    if (apChecked) {
      const apSsid = document.getElementById("apssid");
      if (!apSsid.value.trim()) {
        alert("请输入热点名称！");
        return;
      }
    }

    if (staChecked) {
      const staSsid = document.getElementById("stassid");
      if (!staSsid.value.trim()) {
        alert("请输入无线名称！");
        return;
      }
    }

    const params = new URLSearchParams(new FormData(form));
    const url = window.location.href + "?" + params.toString();

    fetch(url, { method: "GET" })
      .then((res) => res.text())
      .then((data) => {
        showRestartCountdown(parseInt(data) || 9);
      })
      .catch((err) => alert("请求失败：" + err.message));
  });
});