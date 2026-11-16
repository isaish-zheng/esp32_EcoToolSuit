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
 * Show loading overlay and disable interaction
 */
function showLoading() {
  document.getElementById("loadingOverlay").classList.add("active");
  document.body.classList.add("loading");
}

/**
 * Hide loading overlay and enable interaction
 */
function hideLoading() {
  document.getElementById("loadingOverlay").classList.remove("active");
  document.body.classList.remove("loading");
}

/**
 * Get the current path from the URL, e.g., "/filemanager/dir1/"
 * @returns {string} The current path
 */
function getPath() {
  return window.location.pathname;
}

/**
 * Get the current path from the URL, e.g., "/dir1/"
 * @returns {string} The current path
 */
function getCurrentPath() {
  const decodedPath = removePrefix(decodeURIComponent(getPath()), "/filemanager");
  const pathSegments = decodedPath.split("/");
  pathSegments.pop();
  const currentPath = (
    "/" +
    pathSegments
      .filter(function (seg) {
        return seg;
      })
      .join("/") +
    "/"
  ).replace(/\/+/g, "/");

  return currentPath;
}

/**
 * Remove the prefix from a string if it exists
 * @param {string} str - The string to remove the prefix from
 * @param {string} prefix - The prefix to remove
 * @returns {string} The string with the prefix removed
 */
function removePrefix(str, prefix) {
  if (str && str.startsWith(prefix)) {
    return str.slice(prefix.length);
  }
  return str || "";
}

/**
 * Delete a file or folder of a given path
 * @async
 * @param {string} filepath - The path to delete, like "/dir1/file1.txt" or "/dir1/"
 */
async function deleteFileOrFolder(filepath) {
  try {
    const response = await fetch(`/filemanager/delete${filepath}`, { method: "POST" });
    if (![200, 303].includes(response.status)) {
      alert("删除失败！" + "\n" + (await response.text()));
      window.scrollTo(0, gPageScrollY || 0);
      const currentPath = getCurrentPath();
      await loadFileList(currentPath);
      window.scrollTo(0, gPageScrollY || 0);
      return;
    }

    let isResetMSC = true;
    if (getCookie("cookie_ets_auto_reset_msc")) {
      alert("删除完成！");
    } else {
      isResetMSC = confirm("删除完成！要重连 USB MSC 吗？");
    }
    if (isResetMSC) {
      await fetch("/filemanager/reset_msc", { method: "GET" });
    }

    // location.reload();
    gPageScrollY = window.scrollY;
    const currentPath = getCurrentPath();
    await loadFileList(currentPath);
    window.scrollTo(0, gPageScrollY || 0);
  } catch (e) {
    console.error("发生错误：", e);
    alert("发生错误：" + e.message);
  }
}

/**
 * Format file size to human readable string
 * @param {number} bytes - File size in bytes
 * @returns {string} Formatted size string
 */
function formatSize(bytes) {
  if (bytes < 1024) return bytes + " B";
  if (bytes < 1048576) return (bytes / 1024).toFixed(1) + " KB";
  return (bytes / 1048576).toFixed(1) + " MB";
}

/**
 * Get the file list from the server and display it in the table
 * @async
 * @param {string} path - The path to get the file list from, like "/dir1/"
 */
async function loadFileList(path) {
  showLoading();

  try {
    console.log("Loading file list from path: " + path);
    const response = await fetch(`${gUrlPrefix}/filemanager/list${path || "/"}`);
    const data = await response.json();

    const tbody = document.getElementById("file-list");

    // Preserve the first row 'Return to Parent Directory'
    while (tbody.children.length > 1) {
      tbody.removeChild(tbody.lastChild);
    }

    // Add new rows for each file
    let files = data.files;
    files.sort(function (a, b) {
      const aIsDir = a.type === "directory";
      const bIsDir = b.type === "directory";

      if (aIsDir && !bIsDir) return -1; // a < b
      if (!aIsDir && bIsDir) return 1; // a > b

      return a.name.localeCompare(b.name);
    });

    // Show empty directory tip if no files
    if (files.length === 0) {
      const emptyRow = document.createElement("tr");
      const emptyTd = document.createElement("td");
      emptyTd.setAttribute("colspan", "3");
      emptyTd.style.textAlign = "center";
      emptyTd.style.color = "#666";
      emptyTd.style.padding = "40px 0";
      emptyTd.textContent = "此目录为空";
      emptyRow.appendChild(emptyTd);
      tbody.appendChild(emptyRow);
      return;
    }

    files.forEach(function (file) {
      if (!getCookie("cookie_ets_show_system_file") && file.type === "directory" && file.name === "System/") {
        return;
      }

      const tr = document.createElement("tr");

      // Name column
      const nameTd = document.createElement("td");
      nameTd.className = "name-cell";

      let displayName = file.name;
      if (file.type === "directory" && displayName.endsWith("/")) {
        displayName = displayName.slice(0, -1);
      }

      const flexContainer = document.createElement("div");
      flexContainer.className = "name-flex-container";

      const iconSpan = document.createElement("span");
      iconSpan.className = "file-icon";
      iconSpan.textContent = file.type === "directory" ? "📁" : "📄";

      const link = document.createElement("a");
      link.href = "/filemanager" + path + file.name;
      link.textContent = displayName;
      link.className = "file-link";

      flexContainer.appendChild(iconSpan);
      flexContainer.appendChild(link);
      nameTd.appendChild(flexContainer);
      tr.appendChild(nameTd);

      // Size column
      const sizeTd = document.createElement("td");
      if (file.type === "file") {
        sizeTd.textContent = formatSize(parseInt(file.size) || 0);
      } else {
        sizeTd.textContent = "";
      }
      tr.appendChild(sizeTd);

      // Action column
      const actionTd = document.createElement("td");
      if (file.type === "file" || file.type === "directory") {
        const deleteBtn = document.createElement("button");
        deleteBtn.className = "deleteButton";
        deleteBtn.setAttribute("filepath", "/filemanager" + path + file.name);
        deleteBtn.textContent = "删除";
        actionTd.appendChild(deleteBtn);
      }
      tr.appendChild(actionTd);

      tbody.appendChild(tr);
    });
  } catch (e) {
    console.error("加载文件列表失败:", e);
    alert("加载文件列表失败：" + e.message);
  } finally {
    hideLoading();
  }
}

// ============================================================
//  Create Folder Modal Popup
// ============================================================

/**
 * Validate inputs and update the button state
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
    return /[\x00-\x1f<>:"|?*\\/]/.test(path);
  }

  const input = document.getElementById("folderNameInput");
  const error = document.getElementById("folderNameError");
  const confirmBtn = document.getElementById("newFolderConfirmBtn");

  const path = input.value.trim();
  let allValid = true;

  if (path === "") {
    error.textContent = "请输入文件夹名称";
  } else if (_hasInvalidPathChars(path)) {
    error.textContent = '文件夹名称不能包含 / \\ : * ? " < > | 等特殊字符';
  } else if (path.startsWith(".")) {
    error.textContent = '文件夹名称不能以 "." 开头';
  } else if (_getByteLength(path) >= 255) {
    error.textContent = "文件夹名称不能超过 254 个字符";
  } else {
    error.textContent = "";
    input.classList.remove("error-input");
  }
  if (error.textContent.length > 0) {
    input.classList.add("error-input");
    allValid = false;
  }

  confirmBtn.disabled = !allValid;
}

/**
 * Open the create folder modal popup window
 */
function openCreateFolderModal() {
  const overlay = document.getElementById("newFolderOverlay");
  const currentPathDiv = document.getElementById("modalCurrentPath");
  const input = document.getElementById("folderNameInput");
  const error = document.getElementById("folderNameError");
  const confirmBtn = document.getElementById("newFolderConfirmBtn");

  gPageScrollY = window.scrollY;
  document.body.classList.add("no-scroll");
  document.body.style.top = "-" + gPageScrollY + "px";

  overlay.style.display = "flex";
  overlay.classList.add("active");

  input.value = "";
  input.classList.remove("error-input");
  error.textContent = "";
  confirmBtn.disabled = true;

  setTimeout(() => {
    input.focus();
  }, 100);

  const currentPath = getCurrentPath();
  currentPathDiv.innerText = currentPath;

  validateInputs();
}

/**
 * Close the create folder modal popup window
 */
function closeCreateFolderModal() {
  document.body.classList.remove("no-scroll");
  document.body.style.top = "";
  window.scrollTo(0, gPageScrollY || 0);

  const overlay = document.getElementById("newFolderOverlay");
  overlay.style.display = "none";
  overlay.classList.remove("active");
}

/**
 * 确认创建文件夹
 */
async function confirmCreateFolder() {
  validateInputs();

  const currentPathDiv = document.getElementById("modalCurrentPath");
  const input = document.getElementById("folderNameInput");
  const error = document.getElementById("folderNameError");
  const confirmBtn = document.getElementById("newFolderConfirmBtn");
  const path = input.value.trim();

  const currentPath = currentPathDiv.innerText || getCurrentPath();
  const folderPath = currentPath + path + "/";

  try {
    const response = await fetch(`/filemanager/create${folderPath}`, { method: "POST" });
    if (![200, 303].includes(response.status)) {
      alert("新建失败！" + "\n" + (await response.text()));
      const currentPath = getCurrentPath();
      await loadFileList(currentPath);
      closeCreateFolderModal();
      return;
    }

    let isResetMSC = true;
    if (getCookie("cookie_ets_auto_reset_msc")) {
      alert("新建完成！");
    } else {
      isResetMSC = confirm("新建完成！要重连 USB MSC 吗？");
    }
    if (isResetMSC) {
      await fetch("/filemanager/reset_msc", { method: "GET" });
    }

    // location.reload();
    const currentPath = getCurrentPath();
    await loadFileList(currentPath);
    closeCreateFolderModal();
  } catch (e) {
    console.error("发生错误：", e);
    alert("发生错误：" + e.message);
  }
}

/**
 * 绑定新建文件夹弹窗事件
 */
function bindNewFolderEvents() {
  const newFolderBtn = document.getElementById("newFolderBtn");
  const overlay = document.getElementById("newFolderOverlay");
  const closeBtn = document.getElementById("newFolderCloseBtn");
  const input = document.getElementById("folderNameInput");
  const cancelBtn = document.getElementById("newFolderCancelBtn");
  const confirmBtn = document.getElementById("newFolderConfirmBtn");

  if (newFolderBtn) {
    newFolderBtn.addEventListener("click", openCreateFolderModal);
  }
  if (closeBtn) {
    closeBtn.addEventListener("click", closeCreateFolderModal);
  }
  if (input) {
    input.addEventListener("input", validateInputs);
  }
  if (cancelBtn) {
    cancelBtn.addEventListener("click", closeCreateFolderModal);
  }
  if (confirmBtn) {
    confirmBtn.addEventListener("click", confirmCreateFolder);
  }

  if (overlay) {
    overlay.addEventListener("click", function (e) {
      if (e.target === overlay) {
        closeCreateFolderModal();
      }
    });
  }

  document.addEventListener("keydown", function (e) {
    if (e.key === "Escape" && overlay && overlay.style.display === "flex") {
      closeCreateFolderModal();
    }
  });
}

let gHost = null; // Host， like "10.165.119.118:80"
let gUrlPrefix = null; // URL prefix， like "http://10.165.119.118:80"
let gPageScrollY = 0; // Page scroll Y position

// Initialize the page
document.addEventListener("DOMContentLoaded", async function () {
  // For easy to debug
  gHost = window.location.host === "127.0.0.1:5500" ? "10.158.80.244:80" : window.location.host;
  gUrlPrefix = window.location.protocol + "//" + gHost;

  // Get and display the current path
  const currentPath = getCurrentPath();

  const currentPathDiv = document.getElementById("path");
  currentPathDiv.innerText = currentPath;

  // Load the file list
  await loadFileList(currentPath);

  // Handle upload button and return back
  if (currentPath !== "/") {
    const uploadBtn = document.getElementById("upload-button");
    uploadBtn.href = "/filemanager/fm_upload.html#" + encodeURIComponent(currentPath || "/");
  } else {
    // Hide the parent path row if the current path is root
    let parentRow = document.getElementById("parent-path-table-row");
    if (parentRow) {
      parentRow.style.display = "none";
    }
  }

  // File list click event (delete button delegation)
  let fileList = document.getElementById("file-list");
  if (fileList) {
    fileList.addEventListener("click", function (event) {
      let target = event.target;
      if (target.classList && target.classList.contains("deleteButton")) {
        let filepath = target.getAttribute("filepath");
        if (filepath) {
          let cleanPath = removePrefix(filepath, "/filemanager");
          deleteFileOrFolder(cleanPath);
        }
      }
    });
  }

  bindNewFolderEvents();
});