/**
 * File browser allowed selecting file type enum
 */
const BrowserFileType = {
  NONE: { name: "NONE", value: 0, extension: "", isAllowMultiple: false },
  FLASH: {
    name: "FLASH",
    value: 1,
    extension: "SRecord",
    isAllowMultiple: false,
    extensions: [".s19", ".s28", ".s37", ".s", ".s1", ".s2", ".s3", ".sx", ".srec", ".exo", ".mot", ".mxt"],
  },

  /**
   * Create a BrowserFileType enum item by name or value
   * @param {string|number} v - Name or value of the BrowserFileType enum item
   * @returns {Object} BrowserFileType enum item
   * @throws {Error|TypeError}
   *     - Invalid input value in BrowserFileType
   *     - Invalid input name in BrowserFileType
   *     - Invalid input type in BrowserFileType
   */
  create(v) {
    if (typeof v === "number") {
      for (const key of Object.keys(this)) {
        const attr = this[key];
        if (attr && typeof attr === "object" && attr.value === v) {
          return attr;
        }
      }
      throw new Error(`Invalid input value in BrowserFileType: ${v}`);
    }
    if (typeof v === "string") {
      const key = v.trim().toUpperCase();
      if (this[key] && typeof this[key] === "object") {
        return this[key];
      }
      throw new Error(`Invalid input name in BrowserFileType: ${v}`);
    }
    throw new TypeError(`Invalid input type in BrowserFileType: ${v}`);
  },

  /**
   * Check if the file type is FLASH type
   * @param {Object} type - BrowserFileType enum item
   * @returns {boolean} True if the file type is FLASH, otherwise false
   */
  isFlash(type) {
    return type === this.FLASH;
  },
};

/**
 * Parse number, support decimal and 0x/0X hexadecimal, invalid return null
 * @param {string|number} raw - Raw value
 * @returns {number|null} Number parsed or null if invalid
 */
function parseNumber(raw) {
  if (raw === null || raw === undefined) return null;
  let s = String(raw).trim();
  if (s === "") return null;

  let n;
  if (/^0x[0-9a-fA-F]+$/i.test(s)) {
    n = parseInt(s, 16);
  } else if (/^-?\d+$/.test(s)) {
    n = parseInt(s, 10);
  } else {
    return null;
  }
  return Number.isFinite(n) ? n : null;
}

/**
 * Controller
 * @class
 */
class Controller {
  /**
   * Construct function
   */
  constructor() {
    // DOM elements
    this.el = {
      connectBtn: document.getElementById("connectBtn"),
      disconnectBtn: document.getElementById("disconnectBtn"),
      connectionStatus: document.getElementById("connectionStatus"),

      protocol: document.getElementById("protocol"),
      baudrate: document.getElementById("baudrate"),
      requestAddr: document.getElementById("requestAddr"),
      responseAddr: document.getElementById("responseAddr"),
      functionAddr: document.getElementById("functionAddr"),
      functionAddrLabel: document.getElementById("functionAddrLabel"),

      browserDiagFlashFileBtn: document.getElementById("browserDiagFlashFileBtn"),
      confirmedFlashFileName: document.getElementById("confirmedFlashFileName"),

      fileBrowserOverlay: document.getElementById("fileBrowserOverlay"),
      fileBrowserRootBtn: document.getElementById("fileBrowserRootBtn"),
      fileBrowserCloseBtn: document.getElementById("fileBrowserCloseBtn"),
      fileBrowserTitle: document.getElementById("fileBrowserTitle"),
      fileBrowserPath: document.getElementById("fileBrowserPath"),
      fileBrowserList: document.getElementById("fileBrowserList"),
      fileBrowserConfirmBtn: document.getElementById("fileBrowserConfirmBtn"),
      fileBrowserCancelBtn: document.getElementById("fileBrowserCancelBtn"),

      downloadBtn: document.getElementById("downloadBtn"),
      progressBar: document.getElementById("progressBar"),
      progressText: document.getElementById("progressText"),
      progressSection: document.getElementById("progressSection"),

      messageContainer: document.getElementById("messageContainer"),
      clearMsgBtn: document.getElementById("clearMsgBtn"),
    };

    // For easy to debug
    this.host = window.location.host === "127.0.0.1:5500" ? "10.158.80.244:80" : window.location.host;
    this.urlPrefix = window.location.protocol + "//" + this.host;

    // status
    this.ws = null; // WebSocket connection
    this.isConnected = false; // Whether the WebSocket connection is established
    this.isConnecting = false; // Whether the WebSocket connection is being established
    this.isDownloading = false; // Whether the download is in progress
    this.connectTimer = null; // Connect timer
    this.connecTimeout = 5000; // Connect timeout, in milliseconds
    this.isManualDisconnect = false; // Whether the WebSocket connection is manually disconnected
    this.reconnectTimer = null; // Reconnect timer
    this.isReconnecting = false; // Whether the WebSocket connection is being reconnected
    this.reconnectAttempts = 0; // Reconnected attempts
    this.maxReconnectAttempts = 5; // Maximum reconnected attempts
    this.reconnectInterval = 3000; // Reconnected interval, in milliseconds
    this.heartbeatTimer = null; // Heartbeat timer
    this.heartbeatInterval = 15000; // Heartbeat interval, in milliseconds

    this.browserAllowedFileType = BrowserFileType.NONE; //  Allowed selecting file type
    this.browserCurrentPath = "/"; // Current browser path
    this.browserFiles = []; // File object list for current browser path from server
    this.browserSelectedFile = null; // Selected file in browser
    this.browserConfirmedFlashFile = null; // Confirmed flash file in browser

    this.pageScrollY = 0; // Page scroll Y position
    this.scrollLockCount = 0; // Scroll lock count

    // Initialize
    this._bindEvents();
    this._bindVisibilityEvents();
    this._bindNetworkEvents();
    this._bindUnloadEvents();
    this._updateButtons();
    this._updateFunctionAddrLabel();
    this._addMessage("页面已加载，请连接诊断仪", "system");
  }

  // ============================================================
  //  Events bind
  // ============================================================

  /**
   * Bind events
   */
  _bindEvents() {
    this.el.connectBtn.addEventListener("click", () => this.connect(true));
    this.el.disconnectBtn.addEventListener("click", () => this.disconnect());

    this.el.browserDiagFlashFileBtn.addEventListener("click", () => this._openDiagFileBrowser(BrowserFileType.FLASH));

    this.el.downloadBtn.addEventListener("click", () => this.startDownload());

    this.el.clearMsgBtn.addEventListener("click", () => this.clearMessages());

    this.el.fileBrowserCloseBtn.addEventListener("click", () => this._closeDiagFileBrowser(false));
    this.el.fileBrowserCancelBtn.addEventListener("click", () => this._closeDiagFileBrowser(false));
    this.el.fileBrowserConfirmBtn.addEventListener("click", () => this._confirmDiagFileBrowser());
    this.el.fileBrowserOverlay.addEventListener("click", (e) => {
      if (e.target === this.el.fileBrowserOverlay) {
        this._closeDiagFileBrowser(false);
      }
    });

    this.el.fileBrowserRootBtn.addEventListener("click", () => {
      this.browserCurrentPath = "/";
      this._updateDiagBrowserCurrentPath();
      this._loadDiagFileList();
    });

    [this.el.requestAddr, this.el.responseAddr, this.el.functionAddr].forEach((inp) => {
      inp.addEventListener("input", () => this._validateHexInput(inp));
    });

    this.el.protocol.addEventListener("change", () => this._updateFunctionAddrLabel());
  }

  /**
   * Update function address label based on current protocol
   */
  _updateFunctionAddrLabel() {
    const proto = this.el.protocol.value.trim().toUpperCase();
    if (proto === "CCP") {
      this.el.functionAddrLabel.textContent = "站地址";
      this.el.requestAddr.placeholder = "例如 0x100";
      this.el.responseAddr.placeholder = "例如 0x101";
      this.el.functionAddr.placeholder = "例如 0x235";
    } else {
      this.el.functionAddrLabel.textContent = "功能地址";
      this.el.requestAddr.placeholder = "例如 0x791";
      this.el.responseAddr.placeholder = "例如 0x799";
      this.el.functionAddr.placeholder = "例如 0x7DF";
    }
  }

  /**
   * Check valid characters for hex input element
   * @param {string} inputElement - Input element
   * @returns {boolean} True if valid, false otherwise
   */
  _validateHexInput(inputElement) {
    let value = inputElement.value.trim();
    let valid = /^0x[0-9A-Fa-f]{1,8}$/.test(value);
    inputElement.classList.toggle("error", !valid && value !== "");
    return valid;
  }

  /**
   * Check valid characters for hex input elements
   * @param {string} input - Input elements array
   * @returns {boolean} True if valid, false otherwise
   */
  _validateAllInputs(inputElements) {
    let allValid = true;
    for (let i = 0; i < inputElements.length; i++) {
      if (!this._validateHexInput(inputElements[i])) {
        allValid = false;
        break;
      }
    }
    return allValid;
  }

  /**
   * Bind page visibility events
   */
  _bindVisibilityEvents() {
    document.addEventListener("visibilitychange", () => {
      if (document.hidden) {
        console.log("页面隐藏，停止心跳");
        this._stopHeartbeat();
      } else {
        console.log("页面可见");
        if (!this.isConnected && !this.isConnecting && !this.isManualDisconnect && !this.isReconnecting) {
          this._addMessage("页面恢复，重新连接...", "info");
          this.connect(true);
        } else if (this.isConnected) {
          this._sendHeartbeat();
          this._startHeartbeat();
        }
      }
    });
  }

  /**
   * Bind network events
   */
  _bindNetworkEvents() {
    window.addEventListener("online", () => {
      if (!this.isConnected && !this.isConnecting && !this.isManualDisconnect && !this.isReconnecting) {
        this._addMessage("网络恢复，重新连接...", "info");
        this.connect(true);
      }
    });

    window.addEventListener("offline", () => {
      this._addMessage("网络故障", "warning");
    });
  }

  /**
   * Bind page unload events
   */
  _bindUnloadEvents() {
    window.addEventListener("beforeunload", () => {
      this._closeWebSocket();
    });
  }

  // ============================================================
  //  Connect control
  // ============================================================

  /**
   * Connect to the websocket server
   * @param {boolean} isManual - If true then the reset reconnect attempts
   */
  connect(isManual) {
    /**
     * Get the token for websocket connection
     * @returns {string} Token
     */
    const _getToken = () => {
      return "EcoToolSuit";
    };

    /**
     * Get the url for websocket connection
     * @returns {string} url
     */
    const _getWsUrl = () => {
      const proto = window.location.protocol === "https:" ? "wss://" : "ws://";
      return proto + this.host + "/WebSocket/flash?token=" + _getToken();
    };

    if (this.isConnected || this.isConnecting) return;

    // Clear old WebSocket connection
    if (this.ws) {
      try {
        this.ws.close(1000, "重新连接");
      } catch (e) {}
      this.ws = null;
    }

    this._stopReconnectTimer();

    if (isManual) {
      this.reconnectAttempts = 0;
      this.isManualDisconnect = false;
      this._addMessage("正在连接诊断仪...", "info");
    }

    const wsUrl = _getWsUrl();
    this._setConnectStatus("connecting", "连接中...");
    this.isConnecting = true;
    this._updateButtons();

    this._startConnectTimer();

    try {
      this.ws = new WebSocket(wsUrl);
      this.ws.binaryType = "arraybuffer";
      this.ws.onopen = () => this._onWsOpen();
      this.ws.onmessage = (e) => this._onWsMessage(e);
      this.ws.onerror = (e) => this._onWsError(e);
      this.ws.onclose = () => this._onWsClose();
    } catch (e) {
      this._stopConnectTimer();
      this.isConnecting = false;
      this._setConnectStatus("disconnected", "连接失败");
      this.ws = null;
      this._updateButtons();
      this._addMessage("连接失败: " + e.message, "error");
    }
  }

  /**
   * Disconnect to the websocket server
   */
  disconnect() {
    this._closeWebSocket();
    this.isManualDisconnect = true;
    this.browserConfirmedFlashFile = null;
    this._UpdateConfirmedFlashFileName(null);
    this._setConnectStatus("disconnected", "已断开");
    this._addMessage("断开连接", "info");
  }

  /**
   * Start connect timer
   */
  _startConnectTimer() {
    this._stopConnectTimer();
    this.connectTimer = setTimeout(() => {
      if (this.isConnecting) {
        if (this.ws) {
          try {
            this.ws.close();
          } catch (e) {}
          this.ws = null;
        }
        this.isConnecting = false;
        this._setConnectStatus("disconnected", "连接超时");
        this._updateButtons();
        this._addMessage("连接超时", "error");
      }
    }, this.connecTimeout);
  }

  /**
   * Stop connect timer
   */
  _stopConnectTimer() {
    if (this.connectTimer) {
      clearTimeout(this.connectTimer);
      this.connectTimer = null;
    }
  }

  /**
   * Stop reconnect timer
   */
  _stopReconnectTimer() {
    if (this.reconnectTimer) {
      clearTimeout(this.reconnectTimer);
      this.reconnectTimer = null;
    }
  }

  /**
   * Close websocket connection
   */
  _closeWebSocket() {
    if (this.ws) {
      try {
        this.ws.close(1000, "页面关闭");
      } catch (e) {}
      this.ws = null;
    }
    this.isConnected = false;
    this.isConnecting = false;
    this._stopHeartbeat();
    this._stopConnectTimer();
    this._stopReconnectTimer();
  }

  /**
   * Start heartbeat timer
   */
  _startHeartbeat() {
    this._stopHeartbeat();
    this.heartbeatTimer = setInterval(() => {
      this._sendHeartbeat();
    }, this.heartbeatInterval);
  }

  /**
   * Stop heartbeat timer
   */
  _stopHeartbeat() {
    if (this.heartbeatTimer) {
      clearInterval(this.heartbeatTimer);
      this.heartbeatTimer = null;
    }
  }

  /**
   * Send heartbeat message
   */
  _sendHeartbeat() {
    if (!this.isConnected || !this.ws) {
      this._stopHeartbeat();
      return false;
    }

    try {
      this.ws.send("ping");
      return true;
    } catch (e) {
      console.warn("发送心跳失败:", e);
      this._stopHeartbeat();
      return false;
    }
  }

  // ============================================================
  //  WebSocket events handlers
  // ============================================================

  /**
   * Handle websocket open event
   */
  _onWsOpen() {
    this._stopConnectTimer();
    this._stopReconnectTimer();
    this._startHeartbeat();

    this.isConnected = true;
    this.isConnecting = false;
    this.isReconnecting = false;
    this.reconnectAttempts = 0;
    this.isManualDisconnect = false;

    this._setConnectStatus("connected", "已连接");
    this._hideProgress();
    this._addMessage("连接成功", "success");
  }

  /**
   * Handle websocket message event
   */
  _onWsMessage(event) {
    const data = event.data;

    if (typeof data === "string") {
      this._handleWsMsg(data);
    } else if (data instanceof ArrayBuffer) {
      // this._handleBinaryCanPackMsg(data);
      console.warn("WebSocket 接收到 ArrayBuffer 数据:", data);
    } else if (data instanceof Blob) {
      console.warn("WebSocket 接收到 Blob 数据:", data);
    }
  }

  /**
   * Handle websocket error event
   */
  _onWsError(event) {
    console.error("WebSocket 发生错误:", event);
    this._addMessage("WebSocket 发生错误", "error");
    this.isReconnecting = false;
    this._stopReconnectTimer();
  }

  /**
   * Handle websocket close event
   */
  _onWsClose() {
    this._stopConnectTimer();
    this._stopHeartbeat();

    this.isConnected = false;
    this.isConnecting = false;

    this._setConnectStatus("disconnected", "已断开");
    this._updateButtons();
    this._addMessage("已断开连接", "warning");

    // Auto reconnect
    if (!this.isManualDisconnect && this.reconnectAttempts < this.maxReconnectAttempts) {
      this.isReconnecting = true;
      this.reconnectAttempts++;
      this._addMessage(
        "正在尝试自动重连 (" + this.reconnectAttempts + "/" + this.maxReconnectAttempts + ")...",
        "info",
      );
      this.reconnectTimer = setTimeout(() => {
        this.reconnectTimer = null;
        if (!this.isConnected && !this.isConnecting) {
          this.connect(false);
        }
      }, this.reconnectInterval);
    } else if (this.reconnectAttempts >= this.maxReconnectAttempts) {
      this._addMessage("自动重连失败", "error");
      this.isReconnecting = false;
      this._stopReconnectTimer();
    }
  }

  // ============================================================
  //  WebSocket message handlers
  // ============================================================

  /**
   * Recovery parameters from WebSocket server when connection created
   * @param {string} rawProto - Protocol (string like "CCP" or "UDS")
   * @param {string|number} rawBaud - Baudrate (kbps, hex string like "0x1F4" or decimal number)
   * @param {string|number} rawTxId - Tx ID (hex string like "0x791" or decimal number)
   * @param {string|number} rawRxId - Rx ID (hex string like "0x799" or decimal number)
   * @param {string|number} rawAuxId - Aux ID (hex string like "0x7DF" or decimal number)
   */
  _recoveryParams(rawProto, rawBaud, rawTxId, rawRxId, rawAuxId) {
    const proto = rawProto.trim().toUpperCase();
    const baud = parseNumber(rawBaud);
    const txId = parseNumber(rawTxId);
    const rxId = parseNumber(rawRxId);
    const auxId = parseNumber(rawAuxId);

    const validProtos = ["UDS", "CCP"];
    const validBauds = [50, 100, 125, 250, 500, 800, 1000];

    if (proto !== "" && validProtos.includes(proto)) {
      this.el.protocol.value = proto;
      this._updateFunctionAddrLabel();
    } else {
      return;
    }

    if (baud !== null && validBauds.includes(baud)) {
      this.el.baudrate.value = baud;
    }

    if (txId !== null && txId > 0) {
      this.el.requestAddr.value = "0x" + txId.toString(16).toUpperCase();
    }

    if (rxId !== null && rxId > 0) {
      this.el.responseAddr.value = "0x" + rxId.toString(16).toUpperCase();
    }

    if (auxId !== null && auxId > 0) {
      this.el.functionAddr.value = "0x" + auxId.toString(16).toUpperCase();
    }
  }

  /**
   * Handle websocket message
   * @param {string} msg - WebSocket message string
   */
  _handleWsMsg(msg) {
    /**
     * Handle websocket json message
     * @param {object} jsonObj - JavaScript Object Notation (JSON)
     */
    const _handleWsJsonMsg = (jsonObj) => {
      switch (jsonObj.type) {
        case "rcy":
          /* Recovery parameter */
          this._recoveryParams(jsonObj.proto, jsonObj.baud, jsonObj.txid, jsonObj.rxid, jsonObj.auxid);
          break;
        default:
          break;
      }
    };

    console.log(msg);

    if (msg.startsWith("[MSG]")) {
      this._addMessage("[诊断仪] " + msg.substring(5), "info");
      return;
    }

    if (msg.startsWith("[PRG]")) {
      if (!this.isDownloading) {
        this._showProgress();
        this._scrollToMessageSection();
      }
      const subs = msg.substring(5).split("-");
      this._updateProgress(subs[1] || 0.0, "");
      return;
    }

    if (msg.startsWith("[FIN]")) {
      this._updateProgress(100.0);
      this._addMessage("[诊断仪] " + msg.substring(5), "success");
      alert(msg.substring(5));
      this._hideProgress();
      return;
    }

    if (msg.startsWith("[WRN]")) {
      this._addMessage("[诊断仪] " + msg.substring(5), "warning");
      return;
    }

    if (msg.startsWith("[ERR]")) {
      if (this.isDownloading) {
        this._hideProgress();
      }
      this._addMessage("[诊断仪] " + msg.substring(5), "error");
      alert(msg.substring(5));
      return;
    }

    if (msg.startsWith("[JSON]")) {
      try {
        let data = JSON.parse(msg.substring(6));
        _handleWsJsonMsg(data);
      } catch (e) {
        console.error(e);
      }
    }
  }

  /**
   * Handle binary CAN pack message
   * @param {ArrayBuffer} buffer - Binary message buffer
   */
  _handleBinaryCanPackMsg(buffer) {
    /**
     * Format CAN frame for display
     * @param {object} frame - CAN frame
     * @property {number} frame.ff - FF bit (0: standard frame, 1: extended frame)
     * @property {number} [frame.rtr] - RTR bit(0: data frame, 1: remote frame)
     * @property {number} [frame.dlc] - Data length code (0-8)
     * @property {number} frame.id - CAN identifier
     * @property {Buffer|Uint8Array} [frame.data] - Payload data
     */
    const _onCanFrame = (frame) => {
      const idStr = frame.ff
        ? "0x" + frame.id.toString(16).toUpperCase().padStart(8, "0")
        : "0x" + frame.id.toString(16).toUpperCase().padStart(3, "0");

      const dataStr = frame.data.map((b) => b.toString(16).toUpperCase().padStart(2, "0")).join(" ");

      console.log(`CAN: ${idStr} [${frame.dlc}] ${dataStr}`);
    };

    const view = new DataView(buffer);

    if (buffer.byteLength % 13 !== 0) {
      console.warn(`Invalid CAN frame length: ${buffer.byteLength}`);
      return;
    }

    const frameCount = buffer.byteLength / 13;

    for (let i = 0; i < frameCount; i++) {
      const offset = i * 13;

      const head = view.getUint8(offset);
      const ff = (head >> 7) & 1;
      const rtr = (head >> 6) & 1;
      const dlc = head & 0x0f;

      /* Read the CAN ID in big-endian order */
      const id = view.getUint32(offset + 1, false);

      /* Read data */
      const data = [];
      for (let j = 0; j < dlc && j < 8; j++) {
        data.push(view.getUint8(offset + 5 + j));
      }

      _onCanFrame({ ff, rtr, dlc, id, data });
    }
  }

  /**
   * Send websocket message
   * @param {object} data - JavaScript Object
   */
  _sendWsJsonMsg(data) {
    if (!this.isConnected || !this.ws) {
      this._addMessage("未连接到诊断仪", "error");
      return false;
    }
    try {
      this.ws.send(JSON.stringify(data));
      return true;
    } catch (e) {
      this._addMessage("发送失败: " + e.message, "error");
      return false;
    }
  }

  // ============================================================
  //  File browser
  // ============================================================

  /**
   * Open diagnostic device file browser
   * @param {BrowserFileType} fileType - Allowed selecting file type, just FLASH
   */
  _openDiagFileBrowser(fileType) {
    if (!BrowserFileType.isFlash(fileType)) {
      alert(`文件浏览器暂不支持打开 ${fileType.extension}`);
      return;
    }

    this.browserAllowedFileType = fileType;

    this._setBackgroundScroll(false);

    this.el.fileBrowserOverlay.classList.add("active");
    this.el.fileBrowserConfirmBtn.disabled = true;
    this.el.fileBrowserTitle.textContent = `选择文件 [ ${fileType.extension} ]`;

    this.browserSelectedFile = null;
    this.browserCurrentPath = "/";
    this._updateDiagBrowserCurrentPath(null);
    this._loadDiagFileList();

    this._updateButtons();
  }

  /**
   * Close diagnostic device file browser
   * @param {boolean} [isResetConfirmedFile=false] - If true, reset confirmed file, default is false
   */
  _closeDiagFileBrowser(isResetConfirmedFile = false) {
    this._setBackgroundScroll(true);

    this.el.fileBrowserOverlay.classList.remove("active");

    if (isResetConfirmedFile) {
      this.browserConfirmedFlashFile = null;
      this._UpdateConfirmedFlashFileName(null);
    }

    this._updateButtons();
  }

  /**
   * Confirm selected file in diagnostic device file browser, and close file browser
   * @async
   */
  async _confirmDiagFileBrowser() {
    if (!this.browserSelectedFile) {
      alert("请选择文件");
      return;
    }

    if (BrowserFileType.isFlash(this.browserAllowedFileType)) {
      this.browserConfirmedFlashFile = this.browserSelectedFile;
      this._UpdateConfirmedFlashFileName(this.browserSelectedFile);
      this._addMessage("已选择诊断仪文件: " + this.browserConfirmedFlashFile, "success");
      this._closeDiagFileBrowser(false);
      this._updateButtons();
    }
  }

  /**
   * Load file list from diagnostic device http server
   * @async
   */
  async _loadDiagFileList() {
    /* Reset selected file row */
    const _reseSelection = () => {
      this.browserSelectedFile = null;
      this.el.fileBrowserConfirmBtn.disabled = true;
      this.el.fileBrowserList
        .querySelectorAll(".file-browser-item.selected")
        .forEach((el) => el.classList.remove("selected"));
    };

    /**
     * Render file list in file browser
     */
    const _renderFileList = () => {
      /**
       * Format file size to human readable string
       * @param {number} bytes - File size in bytes
       * @returns {string} Formatted size string
       */
      const _formatSize = (bytes) => {
        if (bytes < 1024) return bytes + " B";
        if (bytes < 1048576) return (bytes / 1024).toFixed(1) + " KB";
        return (bytes / 1048576).toFixed(1) + " MB";
      };

      /**
       * Sort files by type and name
       * @param {Array} files - File object list
       * @returns {Array} Sorted file object list
       */
      const _sortFiles = (files) => {
        return files.slice().sort(function (a, b) {
          let aIsDir = a.type === "directory" || a.name.endsWith("/");
          let bIsDir = b.type === "directory" || b.name.endsWith("/");
          if (aIsDir && !bIsDir) return -1;
          if (!aIsDir && bIsDir) return 1;
          return a.name.localeCompare(b.name);
        });
      };

      container.innerHTML = "";

      let sorted = _sortFiles(this.browserFiles);
      if (sorted.length === 0) {
        if (this.browserCurrentPath !== "/") {
          this._addParentDirRowInDiagFileBrowser(container);
        }
        let emptyMsg = document.createElement("div");
        emptyMsg.className = "file-browser-empty";
        emptyMsg.textContent = "此目录为空";
        container.appendChild(emptyMsg);
        return;
      }

      if (this.browserCurrentPath !== "/") {
        this._addParentDirRowInDiagFileBrowser(container);
      }

      sorted.forEach((file) => {
        if (file.type === "directory" && file.name === "System/") {
          return;
        }

        let isDir = file.type === "directory" || file.name.endsWith("/");
        let div = document.createElement("div");
        div.className = "file-browser-item";
        div.dataset.name = file.name;
        div.dataset.isDir = isDir;

        let iconSpan = document.createElement("span");
        iconSpan.className = "icon";
        if (isDir) {
          iconSpan.textContent = "📁";
          iconSpan.classList.add("dir-icon");
        } else {
          iconSpan.textContent = "📄";
          iconSpan.classList.add("file-icon");
        }
        div.appendChild(iconSpan);

        let nameSpan = document.createElement("span");
        nameSpan.className = "name";

        let displayName = file.name;
        if (isDir && displayName.endsWith("/")) {
          displayName = displayName.slice(0, -1);
        }
        nameSpan.textContent = displayName;
        div.appendChild(nameSpan);

        if (!isDir && file.size) {
          let sizeSpan = document.createElement("span");
          sizeSpan.className = "size";
          sizeSpan.textContent = _formatSize(parseInt(file.size) || 0);
          div.appendChild(sizeSpan);
        }

        div.addEventListener("click", (event) => {
          let targetDiv = event.currentTarget;
          let isDirectory = targetDiv.dataset.isDir === "true";
          let name = targetDiv.dataset.name;

          if (isDirectory) {
            let newPath = this.browserCurrentPath + name;
            if (!newPath.endsWith("/")) newPath += "/";
            this.browserCurrentPath = newPath;
            this._updateDiagBrowserCurrentPath(newPath);
            this._loadDiagFileList();
          } else {
            if (!this.browserAllowedFileType.extensions.some((ext) => name.endsWith(ext.toLowerCase()))) {
              _reseSelection();
              return;
            }
            if (targetDiv.classList.contains("selected")) {
              _reseSelection();
              return;
            }
            _reseSelection();
            targetDiv.classList.add("selected");
            this.browserSelectedFile = this.browserCurrentPath + name;
            this.el.fileBrowserConfirmBtn.disabled = false;
          }
        });

        container.appendChild(div);
      });
    };

    _reseSelection();

    let container = this.el.fileBrowserList;
    container.innerHTML = '<div class="file-browser-loading">加载中...</div>';
    try {
      let url = this.urlPrefix + "/filemanager/list" + this.browserCurrentPath;
      let response = await fetch(url);

      if (!response.ok) {
        throw new Error(response.status + " " + response.statusText);
      }

      let data = await response.json();
      this.browserFiles = data.files || [];
      _renderFileList();
    } catch (e) {
      this.el.fileBrowserList.innerHTML = '<div class="file-browser-empty">加载失败: ' + e.message + "</div>";
    }
  }

  /**
   * Add a row for parent directory in diagnostic device file browser
   * @param {HTMLElement} container - Container element
   */
  _addParentDirRowInDiagFileBrowser(container) {
    let parentDiv = document.createElement("div");
    parentDiv.className = "file-browser-item";
    parentDiv.style.cursor = "pointer";
    parentDiv.style.color = "#ffb74d";
    parentDiv.style.borderBottom = "1px solid #333";
    parentDiv.style.marginBottom = "4px";
    parentDiv.innerHTML = '<span class="name">（返回上一级）</span>';
    parentDiv.addEventListener("click", () => {
      let path = this.browserCurrentPath;
      if (path.endsWith("/")) {
        path = path.slice(0, -1);
      }
      let lastSlash = path.lastIndexOf("/");
      if (lastSlash > 0) {
        this.browserCurrentPath = path.substring(0, lastSlash + 1);
      } else {
        this.browserCurrentPath = "/";
      }
      this._updateDiagBrowserCurrentPath();
      this._loadDiagFileList();
    });
    container.appendChild(parentDiv);
  }

  // ============================================================
  //  Flash
  // ============================================================

  /**
   * Start flash
   */
  startDownload() {
    if (!this.isConnected) {
      this._addMessage("请连接诊断仪", "error");
      return;
    }
    if (!this.browserConfirmedFlashFile) {
      this._addMessage("请选择文件", "error");
      return;
    }
    if (this.isDownloading) {
      this._addMessage("刷写进行中，请勿重复操作", "warning");
      return;
    }
    if (!this._validateAllInputs([this.el.requestAddr, this.el.responseAddr, this.el.functionAddr])) {
      this._addMessage("请检查地址参数", "error");
      return;
    }

    let params = {
      proto: this.el.protocol.value.trim(),
      baud: parseInt(this.el.baudrate.value.trim()),
      req_addr: parseInt(this.el.requestAddr.value.trim(), 16),
      resp_addr: parseInt(this.el.responseAddr.value.trim(), 16),
      func_addr: parseInt(this.el.functionAddr.value.trim(), 16),
    };

    let request = {
      type: "start_flash",
      file: this.browserConfirmedFlashFile,
      params: params,
    };

    this._addMessage("开始刷写: " + this.browserConfirmedFlashFile, "info");

    if (this._sendWsJsonMsg(request)) {
      this._showProgress();
    }

    this._scrollToMessageSection();
  }

  /**
   * Show progress bar
   */
  _showProgress() {
    this.isDownloading = true;
    this._updateButtons();

    this.el.progressSection.style.display = "block";
    this._updateProgress(0.0);
  }

  /**
   * Hide progress bar
   */
  _hideProgress() {
    this.isDownloading = false;
    this._updateButtons();

    this.el.progressSection.style.display = "none";
    this._updateProgress(0.0);
  }

  /**
   * Update progress bar
   * @param {string|number} percent - Progress percent, 0.0~100.0
   * @param {string} text - Progress text, default empty
   */
  _updateProgress(percent, text = "") {
    this.el.progressBar.style.width = parseInt(percent) + "%";
    this.el.progressText.textContent = `${text ? text + "B - " : ""}${percent}%`;
  }

  // ============================================================
  //  UI refresh
  // ============================================================

  /**
   * Set background page scroll status
   * @param {boolean} isScroll - True to enable scroll, false to disable
   */
  _setBackgroundScroll(isScroll) {
    if (isScroll) {
      this.scrollLockCount = Math.max(0, this.scrollLockCount - 1);
      if (this.scrollLockCount === 0) {
        document.body.classList.remove("no-scroll");
        document.body.style.top = "";
        window.scrollTo(0, this.pageScrollY || 0);
      }
    } else {
      if (this.scrollLockCount === 0) {
        this.pageScrollY = window.scrollY;
        document.body.classList.add("no-scroll");
        document.body.style.top = "-" + this.pageScrollY + "px";
      }
      this.scrollLockCount++;
    }
  }

  /**
   * Scroll to page bottom
   */
  _scrollToPageBottom() {
    requestAnimationFrame(() => {
      requestAnimationFrame(() => {
        setTimeout(() => {
          window.scrollTo({
            top: document.documentElement.scrollHeight,
            behavior: "smooth",
          });
        }, 100);
      });
    });
  }

  /**
   * Scroll the page to the bottom of the message section
   * so that it's just 20px above the bottom of the viewport and the container is fully visible.
   */
  _scrollToMessageSection() {
    const el = this.el.messageContainer;
    requestAnimationFrame(() => {
      requestAnimationFrame(() => {
        setTimeout(() => {
          const rect = el.getBoundingClientRect();
          const scrollTop = window.scrollY || window.pageYOffset;
          const elBottomAbs = rect.bottom + scrollTop;
          const target = elBottomAbs - window.innerHeight + 20;

          window.scrollTo({
            top: Math.max(0, target),
            behavior: "smooth",
          });
        }, 100);
      });
    });
  }

  /**
   * Update connection status
   * @param {string} state - Connection state, 'connected', 'disconnected', 'connecting'
   * @param {string} text - Description text, like '已连接', '已断开', '连接超时', '连接失败', '连接中...'
   */
  _setConnectStatus(state, text) {
    this.el.connectionStatus.className = "status-text " + state;

    let icons = { connected: "●", disconnected: "●", connecting: "◉" };
    this.el.connectionStatus.textContent = (icons[state] || "●") + " " + text;
  }

  /**
   * Update the currently path shown in diagnostic device file browser
   * @param {string|null} path - Currently path; null will show '/'
   */
  _updateDiagBrowserCurrentPath(path) {
    const el = this.el.fileBrowserPath;
    const hasPath = path != null && String(path).trim() !== "";
    el.textContent = hasPath ? path : "/";
  }

  /**
   * Update the currently confirmed flash file name shown in the interface
   * @param {string|null} name - Name of the confirmed flash file; null if no file is confirmed, will show '未选择文件'
   */
  _UpdateConfirmedFlashFileName(name) {
    const el = this.el.confirmedFlashFileName;
    const hasFile = name != null && String(name).trim() !== "";
    el.textContent = hasFile ? name : "未选择文件";
    el.classList.toggle("selected", hasFile);
  }

  /**
   * Update buttons status
   */
  _updateButtons() {
    let conn = this.isConnected;
    let hasFile = this.browserConfirmedFlashFile !== null;
    let downloading = this.isDownloading;
    let paramDisabled = !conn || downloading;

    this.el.connectBtn.disabled = conn || this.isConnecting;
    this.el.disconnectBtn.disabled = !conn || downloading;

    this.el.protocol.disabled = paramDisabled;
    this.el.baudrate.disabled = paramDisabled;
    this.el.requestAddr.disabled = paramDisabled;
    this.el.responseAddr.disabled = paramDisabled;
    this.el.functionAddr.disabled = paramDisabled;

    this.el.browserDiagFlashFileBtn.disabled = !conn || downloading;

    this.el.downloadBtn.disabled = !conn || !hasFile || downloading;
  }

  // ============================================================
  //  Message logging
  // ============================================================

  /**
   * Add a message to the message container
   * @param {string} text - Message text
   * @param {string} type - Message type, 'system', 'info', 'success', 'warning', 'error'
   */
  _addMessage(text, type) {
    type = type || "system";
    let container = this.el.messageContainer;
    let msg = document.createElement("div");
    msg.className = "message " + type;

    let time = new Date();
    let timeStr = time.toLocaleTimeString("zh-CN", { hour12: false });

    let span = document.createElement("span");
    span.className = "time";
    span.textContent = "[" + timeStr + "]";
    msg.appendChild(span);

    let textSpan = document.createElement("span");
    textSpan.textContent = text;
    msg.appendChild(textSpan);

    container.appendChild(msg);
    container.scrollTop = container.scrollHeight;
  }

  /**
   * Clear all messages
   */
  clearMessages() {
    this.el.messageContainer.innerHTML = "";
    this._addMessage("日志已清空", "system");
  }

  // ============================================================
  // Static factory methods
  // ============================================================

  /**
   * Initialize the controller
   * @returns {Controller} Controller instance
   */
  static init() {
    return new Controller();
  }
}

// Initialize the controller when the DOM is ready
document.addEventListener("DOMContentLoaded", function () {
  let controller = Controller.init();
  controller.connect(true);
  window.controller = controller;
});