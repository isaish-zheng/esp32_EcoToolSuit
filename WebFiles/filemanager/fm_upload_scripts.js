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
 * Show loading overlay
 * @param {string} text - Loading text to display
 */
function showLoading(text, color = "#4fc3f7") {
  return;
  const overlay = document.getElementById("loadingOverlay");
  const loadingText = overlay.querySelector(".loading-text");
  if (loadingText) {
    loadingText.textContent = text || "上传中...";
    loadingText.style.color = color;
  }
  overlay.classList.add("active");
  document.body.classList.add("loading");
}

/**
 * Hide loading overlay
 */
function hideLoading() {
  document.getElementById("loadingOverlay").classList.remove("active");
  document.body.classList.remove("loading");
}

/**
 * Get the upload path from the URL hash
 * @returns {string} The upload path, like "/dir/"
 */
function getUploadPath() {
  const hash = window.location.hash;
  if (hash && hash !== "" && hash !== "#") {
    if (hash.startsWith("#")) {
      return decodeURIComponent(hash.substring(1));
    }
    return "/";
  }
  return "/";
}

/**
 * Validate inputs and update the upload button state
 */
function validateInputs() {
  /**
   * Calculate UTF-8 byte length of a string
   * @param {string} str - The string to measure
   * @returns {number} Byte length
   */
  function _getByteLength(str) {
    return new TextEncoder().encode(str).length;
  }

  /**
   * Check for invalid filesystem characters in a path
   * @param {string} path - The path to check
   * @returns {boolean} True if invalid characters are found
   */
  function _hasInvalidPathChars(path) {
    return /[\x00-\x1f<>:"|?*\\]/.test(path);
  }

  /**
   * Check for invalid filesystem characters in a filename
   * @param {string} fileName - The filename to check
   * @returns {boolean} True if invalid characters are found
   */
  function _hasInvalidFileNameChars(fileName) {
    return /[\x00-\x1f<>:"|?*\\/]/.test(fileName);
  }

  const uploadPath = uploadPathInput.value;
  const fileName = fileNameInput.value;
  let allValid = true;

  // Validate upload path
  if (
    !uploadPath.startsWith("/") ||
    !uploadPath.endsWith("/") ||
    _hasInvalidPathChars(uploadPath) ||
    uploadPath.startsWith("/upload/") ||
    uploadPath.startsWith("/api/") ||
    /\/\//.test(uploadPath) ||
    _getByteLength(uploadPath) >= 255
  ) {
    pathError.textContent = "目标路径必须以 / 开头和结尾，不含非法字符，不超过254字节，不能以 /upload/ 或 /api/ 开头。";
  } else {
    pathError.textContent = "";
    uploadPathInput.classList.remove("error-input");
  }
  if (pathError.textContent.length > 0) {
    uploadPathInput.classList.add("error-input");
    allValid = false;
  }

  // Validate file name
  if (
    _hasInvalidFileNameChars(fileName) ||
    _getByteLength(fileName) >= 64 ||
    // fileName === "upload.html" ||
    fileName === "api" ||
    // fileName === "settings.html" ||
    fileName.trim() !== fileName ||
    fileName.endsWith(".") ||
    fileName === "" ||
    fileName === "." ||
    fileName === ".."
  ) {
    nameError.textContent = '文件名包含非法字符（< > : " | ? * \\ /），不超过63字节，不能是保留名称。';
  } else {
    nameError.textContent = "";
    fileNameInput.classList.remove("error-input");
  }
  if (nameError.textContent.length > 0) {
    fileNameInput.classList.add("error-input");
    allValid = false;
  }

  if (_getByteLength(uploadPath) + _getByteLength(fileName) >= 255) {
    nameError.textContent = "目标路径和文件名的总长度不能超过254字节。";
    fileNameInput.classList.add("error-input");
    allValid = false;
  }

  uploadButton.disabled = !allValid || !selectedFile;
}

/**
 * Handle file selection
 * @param {File} file - The selected file
 */
function handleFile(file) {
  if (!file) return;

  selectedFile = file;

  // Update upload area display
  uploadArea.innerHTML = `
        <div class="upload-icon">📄</div>
        <div class="upload-text" style="color:#4caf50;">
            <code style="font-size:0.9rem;">${file.name}</code>
        </div>
        <div style="font-size:0.8rem;opacity:0.6;">
            ${(file.size / 1024).toFixed(2)} KB
        </div>
        <div style="font-size:0.7rem;opacity:0.4;margin-top:4px;">
            （点击更改文件）
        </div>
    `;
  uploadArea.classList.add("has-file");

  // Show form
  uploadForm.classList.add("visible");
  uploadForm.style.display = "block";

  // Set filename
  fileNameInput.value = file.name;

  validateInputs();
}

/**
 * Handle the upload process
 * @async
 */
async function handleUpload() {
  if (!selectedFile) return;

  const uploadPath = uploadPathInput.value;
  const fileName = fileNameInput.value;
  const url = `/filemanager/upload${uploadPath + fileName}`;

  // Disable form elements
  uploadButton.disabled = true;
  uploadPathInput.disabled = true;
  fileNameInput.disabled = true;
  uploadArea.classList.add("disabled");

  showLoading((progressDiv.textContent = "⏳ 准备上传..."), (progressDiv.style.color = "#ffb74d"));

  const xhr = new XMLHttpRequest();
  xhr.open("POST", url, true);

  xhr.upload.onprogress = function (event) {
    if (event.lengthComputable) {
      const percent = Math.round((event.loaded / event.total) * 100);
      if (percent < 100) {
        showLoading((progressDiv.textContent = `⏳ 上传中... ${percent}%`), (progressDiv.style.color = "#4fc3f7"));
      } else {
        showLoading((progressDiv.textContent = "⏳ 诊断仪处理中..."), (progressDiv.style.color = "#4fc3f7"));
      }
    } else {
      showLoading((progressDiv.textContent = "⏳ 上传中..."), (progressDiv.style.color = "#4fc3f7"));
    }
  };

  xhr.onload = async function () {
    hideLoading();
    if (xhr.status === 200) {
      progressDiv.textContent = "✅ 上传完成！";
      progressDiv.style.color = "#4caf50";
      try {
        let isResetMSC = true;
        if (getCookie("cookie_ets_auto_reset_msc")) {
          alert("上传完成！");
        } else {
          isResetMSC = confirm("上传完成！要重连 USB MSC 吗？");
        }
        if (isResetMSC) {
          await fetch("/filemanager/reset_msc", { method: "GET" });
        }
      } catch (e) {
        console.error("发生错误！", e);
        alert("发生错误！" + "\n" + e.message);
      }
      window.location.href = "/filemanager" + uploadPath;
    } else {
      progressDiv.textContent = "❌ 上传失败！" + xhr.responseText;
      progressDiv.style.color = "#ef5350";
      alert("上传失败！" + "\n" + xhr.responseText);
      // Re-enable form elements
      uploadButton.disabled = false;
      uploadPathInput.disabled = false;
      fileNameInput.disabled = false;
      uploadArea.classList.remove("disabled");
      window.location.href = "/filemanager" + uploadPath;
    }
  };

  xhr.onerror = function () {
    hideLoading();
    progressDiv.textContent = "❌ 上传失败！发生错误！";
    progressDiv.style.color = "#ef5350";
    alert("上传失败！发生错误！");
    // Re-enable form elements
    uploadButton.disabled = false;
    uploadPathInput.disabled = false;
    fileNameInput.disabled = false;
    uploadArea.classList.remove("disabled");
    window.location.href = "/filemanager" + uploadPath;
  };

  xhr.send(selectedFile);
}

// DOM
let returnBtn = null;
let refreshBtn = null;
let pathDisplay = null;
let uploadArea = null;
let uploadForm = null;
let uploadPathInput = null;
let fileNameInput = null;
let pathError = null;
let nameError = null;
let uploadButton = null;
let progressDiv = null;

let selectedFile = null;

// Initialize the page
document.addEventListener("DOMContentLoaded", function () {
  // DOM elements
  returnBtn = document.getElementById("return-button");
  refreshBtn = document.getElementById("refresh-button");
  pathDisplay = document.getElementById("pathDisplay");
  uploadArea = document.getElementById("uploadArea");
  uploadForm = document.getElementById("uploadForm");
  uploadPathInput = document.getElementById("uploadPath");
  fileNameInput = document.getElementById("fileName");
  pathError = document.getElementById("pathError");
  nameError = document.getElementById("nameError");
  uploadButton = document.getElementById("uploadButton");
  progressDiv = document.getElementById("progress");

  // Return button click event
  returnBtn.addEventListener("click", function (e) {
    e.preventDefault();
    window.location.href = "/filemanager" + uploadPath;
  });

  // Refresh button click event
  refreshBtn.addEventListener("click", function (e) {
    e.preventDefault();
    window.location.reload();
  });

  // Set path display
  const uploadPath = getUploadPath();
  pathDisplay.textContent = uploadPath;

  // Set upload path input
  uploadPathInput.value = uploadPath;

  // Drag & drop functionality
  uploadArea.addEventListener("dragover", function (e) {
    e.preventDefault();
    uploadArea.classList.add("drag-over");
  });

  uploadArea.addEventListener("dragleave", function () {
    uploadArea.classList.remove("drag-over");
  });

  uploadArea.addEventListener("drop", function (e) {
    e.preventDefault();
    uploadArea.classList.remove("drag-over");
    handleFile(e.dataTransfer.files[0]);
  });

  // Click upload area to open file dialog
  uploadArea.addEventListener("click", function () {
    const input = document.createElement("input");
    input.type = "file";
    input.onchange = (e) => handleFile(e.target.files[0]);
    input.click();
  });

  // Input event listeners
  uploadPathInput.addEventListener("input", validateInputs);
  fileNameInput.addEventListener("input", validateInputs);

  // Upload button click
  uploadButton.addEventListener("click", handleUpload);
});