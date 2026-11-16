/**
 * SDO client request command enum
 * @property {number} READ - Read data from SDO server
 * @property {number} WRITE - Write data to SDO server
 * @property {number} QWRITE - Custom Command 'Quick Write', the data being written is determined by the SDO server
 * @property {number} START - Start SDO client task
 * @property {number} STOP - Stop SDO client task
 * @property {number} START_CAN_BRG - Start CAN bridge
 * @property {number} STOP_CAN_BRG - Stop CAN bridge
 */
const SdoClientReqCmd = {
  READ: 0x00,
  WRITE: 0x01,
  QWRITE: 0x02,
  START: 0x10,
  STOP: 0x11,
  START_CAN_BRG: 0x20,
  STOP_CAN_BRG: 0x21,
};

/**
 * SDO client response status enum
 * @property {number} OK - Execute cmd finished normally
 * @property {number} FAIL - Execute cmd failed
 * @property {number} TIMEOUT - Execute cmd timeout, it could be a bus error or the SDO server is shut down
 * @property {number} SDOCLOSED - SDO client task is closed
 * @property {number} SDOHASRUN - SDO client task is running
 * @property {number} CANBRGCLOSED - CAN bridge task is closed
 * @property {number} CANBRGHASRUN - CAN bridge task is running
 */
const SdoClientResStatus = {
  OK: 0x00,
  FAIL: 0x01,
  TIMEOUT: 0x02,
  SDOCLOSED: 0xa0,
  SDOHASRUN: 0xa1,
  CANBRGCLOSED: 0xb0,
  CANBRGHASRUN: 0xb1,
  CANBRGAUTOSTOP: 0xb2,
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
 * Bind click, double-click and long-press events to an element
 * @param {HTMLElement} el - Target element
 * @param {Object} handlers - Event handlers
 * @param {Function|undefined} handlers.onClick - Single click handler
 * @param {Function|undefined} handlers.onDoubleClick - Double click handler
 * @param {Function|undefined} handlers.onLongPress - Long press handler
 * @param {number} [handlers.longPressMs=800] - Long press threshold, default is 800ms
 * @param {number} [handlers.doubleClickMs=300] - Double click threshold, default is 300ms
 */
function bindTapEvents(el, { onClick, onDoubleClick, onLongPress, longPressMs = 800, doubleClickMs = 300 } = {}) {
  let longPressTimer = null;
  let clickTimer = null;
  let isLongPress = false;

  // Press begin
  const _onPressBegin = (e) => {
    e.preventDefault();

    isLongPress = false;

    longPressTimer = setTimeout(() => {
      isLongPress = true;
      if (onLongPress) onLongPress(e);
    }, longPressMs);
  };

  // Press end
  const _onPressEnd = (e) => {
    e.preventDefault();

    if (longPressTimer) {
      clearTimeout(longPressTimer);
      longPressTimer = null;
    }

    // If it's a long press, ignore the subsequent click
    if (isLongPress) {
      isLongPress = false;
      return;
    }

    if (clickTimer) {
      // Second click: cancel single click, execute double click
      clearTimeout(clickTimer);
      clickTimer = null;
      if (onDoubleClick) onDoubleClick(e);
    } else {
      // First click: delay execution of single click
      clickTimer = setTimeout(() => {
        clickTimer = null;
        if (onClick) onClick(e);
      }, doubleClickMs);
    }
  };

  // Press cancel, like mouse leave
  const _onPressCancel = (e) => {
    e.preventDefault();

    if (longPressTimer) {
      clearTimeout(longPressTimer);
      longPressTimer = null;
    }
  };

  // Mouse event
  el.addEventListener("mousedown", _onPressBegin);
  el.addEventListener("mouseup", _onPressEnd);
  el.addEventListener("mouseleave", _onPressCancel);

  // Touch event
  // el.addEventListener('touchstart', _onPressBegin, { passive: true });
  // el.addEventListener('touchend', _onPressEnd);
  // el.addEventListener('touchcancel', _onPressCancel);

  // Prevent browser default double click behavior (like avoid text selection)
  el.addEventListener("click", (e) => e.preventDefault());
  el.addEventListener("dblclick", (e) => e.preventDefault());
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

      baudrate: document.getElementById("baudrate"),

      canrecDataSection: document.getElementById("canrecDataSection"),
      canrecTableBody: document.getElementById("canrecTableBody"),
      canrecStartBtn: document.getElementById("canrecStartBtn"),
      canrecStopBtn: document.getElementById("canrecStopBtn"),

      canrecDetailOverlay: document.getElementById("canrecDetailOverlay"),
      canrecDetailCloseBtn: document.getElementById("canrecDetailCloseBtn"),
      canrecDetailDeleteBtn: document.getElementById("canrecDetailDeleteBtn"),
      canrecDetailExportBtn: document.getElementById("canrecDetailExportBtn"),
      canrecDetailStart: document.getElementById("canrecDetailStart"),
      canrecDetailEnd: document.getElementById("canrecDetailEnd"),
      canrecDetailCount: document.getElementById("canrecDetailCount"),
      canrecDetailStatus: document.getElementById("canrecDetailStatus"),

      messageContainer: document.getElementById("messageContainer"),
      clearMsgBtn: document.getElementById("clearMsgBtn"),
      canRxIndicator: document.getElementById("canRxIndicator"),
    };

    // For easy to debug
    this.host = window.location.host === "127.0.0.1:5500" ? "10.158.80.244:80" : window.location.host;
    this.urlPrefix = window.location.protocol + "//" + this.host;

    // status
    this.ws = null; // WebSocket connection
    this.isConnected = false; // Whether the WebSocket connection is established
    this.isConnecting = false; // Whether the WebSocket connection is being established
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

    this.canRecordsCache = new Map(); // key(startTime ts) -> { startTime, stopTime, status, frames: [],
    //                                                          tr, endTd, countTd, }
    this.activeRecordKey = null; // Current active record key, null means no active record
    this.frameCountRefreshInterval = 1000; // Frame count refresh interval, in milliseconds
    this.frameCountRefreshTimer = null; // Frame count refresh timer
    this.canRecordMaxFrames = 1000000; // CAN record max frames, prevent memory overflow
    this.pendingSdoRequests = new Map(); // Pending SDO requests: id -> { resolve, reject, timer }
    this.sdoRequestTimeout = 3000; // SDO request timeout, in milliseconds

    this.editingRecordKey = null; // Editing record key, used when open record detail window

    this.isCanBrgRunning = false; // Whether the CAN bridge is running
    this.canRxIndicatorLastFlashTime = 0; // CAN RX indicator last flash time
    this.canRxIndicatorFlashInterval = 200; // CAN RX indicator flash  interval time, in milliseconds
    this.rxCanFrameCount = 0; // Received frame count
    this.rxStatsTimer = setInterval(() => {
      console.log(`[CAN RX] ${this.rxCanFrameCount}`);
    }, 5000);

    this.pageScrollY = 0; // Page scroll Y position
    this.scrollLockCount = 0; // Scroll lock count

    // Initialize
    this._bindEvents();
    this._bindVisibilityEvents();
    this._bindNetworkEvents();
    this._bindUnloadEvents();
    this._updateButtons();
    this._addMessage("页面已加载，请连接诊断仪", "system");
    this._showCanrecTableEmpty();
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

    this.el.clearMsgBtn.addEventListener("click", () => this.clearMessages());
    this.el.canRxIndicator.addEventListener("animationend", () => {
      this.el.canRxIndicator.classList.remove("flash");
    });

    /* CAN record */
    this.el.canrecStartBtn.addEventListener("click", async () => {
      const ok = await this._startCanBrg();
      if (ok) {
        this.isCanBrgRunning = true;
        this._startRecord();
        this._updateButtons();
      }
    });
    this.el.canrecStopBtn.addEventListener("click", async () => {
      const ok = await this._stopCanBrg();
      if (ok) {
        this.isCanBrgRunning = false;
        this._stopRecord();
        this._updateButtons();
      }
    });

    /* Record detail window */
    this.el.canrecDetailCloseBtn.addEventListener("click", () => this._closeRecordDetail());
    this.el.canrecDetailOverlay.addEventListener("click", (e) => {
      if (e.target === this.el.canrecDetailOverlay) this._closeRecordDetail();
    });
    this.el.canrecDetailExportBtn.addEventListener("click", () => this._exportRecordAsc());
    this.el.canrecDetailDeleteBtn.addEventListener("click", () => this._deleteRecord());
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
      if (this.isConnected && this.ws) {
        try {
          const params = {
            id: 0,
            cmd: SdoClientReqCmd.STOP_CAN_BRG,
            baud: parseInt(this.el.baudrate.value.trim(), 10),
            nodeid: 0,
            index: 0,
            subindex: 0,
            data: [],
          };
          this.ws.send(
            JSON.stringify({
              type: "sdo",
              params: params,
            }),
          );
        } catch (e) {
          console.error("发送停止 CAN Bridge 命令失败:", e);
        }
      }

      this._closeWebSocket();
    });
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
      return proto + this.host + "/WebSocket/canrec?token=" + _getToken();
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
   * @async
   */
  async disconnect() {
    this.isCanBrgRunning = false;
    this._updateButtons();
    this._stopRecord();
    await this._stopCanBrg();
    this._closeWebSocket();
    this.isManualDisconnect = true;
    this._setConnectStatus("disconnected", "已断开");
    this._addMessage("断开连接", "info");
    this.rxCanFrameCount = 0;
  }

  /**
   * Start connect timer
   */
  _startConnectTimer() {
    this._stopConnectTimer();
    this.connectTimer = setTimeout(() => {
      this.connectTimer = null;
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
   * Start reconnect timer
   */
  _startReconnectTimer() {
    this._stopReconnectTimer();
    this.reconnectTimer = setTimeout(() => {
      this.reconnectTimer = null;
      if (!this.isConnected && !this.isConnecting) {
        this.connect(false);
      }
    }, this.reconnectInterval);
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
    this._updateButtons();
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
      this._handleBinaryCanPackMsg(data);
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
    this.isCanBrgRunning = false;
    this._stopRecord();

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
      this._startReconnectTimer();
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
   * @param {string|number} rawBaud - Baudrate (kbps, hex string like "0x1F4" or decimal number)
   */
  _recoveryParams(rawBaud) {
    const baud = parseNumber(rawBaud);

    const validBauds = [50, 100, 125, 250, 500, 800, 1000];
    if (baud !== null && validBauds.includes(baud)) {
      this.el.baudrate.value = baud;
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
        case "sdo":
          /* SDO response */
          this._resolveSdoResponse(jsonObj.id, jsonObj.status, jsonObj.data);
          break;
        case "rcy":
          /* Recovery parameter */
          this._recoveryParams(jsonObj.baud);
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

    if (msg.startsWith("[FIN]")) {
      this._addMessage("[诊断仪] " + msg.substring(5), "success");
      return;
    }

    if (msg.startsWith("[WRN]")) {
      this._addMessage("[诊断仪] " + msg.substring(5), "warning");
      return;
    }

    if (msg.startsWith("[ERR]")) {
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
    const view = new DataView(buffer);

    if (buffer.byteLength % 13 !== 0) {
      console.warn(`Invalid CAN frame length: ${buffer.byteLength}`);
      return;
    }

    const frameCount = buffer.byteLength / 13;
    this.rxCanFrameCount += frameCount;

    for (let i = 0; i < frameCount; i++) {
      const offset = i * 13;

      const head = view.getUint8(offset);
      const ff = (head >> 7) & 1;
      const rtr = (head >> 6) & 1;
      const dlc = head & 0x0f;

      /* Read the CAN ID in big-endian order */
      const id = view.getUint32(offset + 1, false);

      /* Read data */
      const data = new Array(dlc);
      for (let j = 0; j < dlc && j < 8; j++) {
        data[j] = view.getUint8(offset + 5 + j);
      }

      this._updateLiveData({ ff, rtr, dlc, id, data });
    }

    if (frameCount > 0) {
      this._flashCanRxIndicator();
    }
  }

  /**
   * Send websocket message
   * @param {object} data - JavaScript Object
   * @returns {boolean} - True if message sent successfully, false otherwise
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

  /**
   * Send an SDO read/write/start request and wait for the response
   * @param {SdoClientReqCmd} cmd - Command type
   * @param {ServiceDataObject} doObj - The target data object(null for start/stop)
   * @param {Uint8Array} data - Data buffer for write request(empty for other)
   * @returns {Promise<{status: SdoClientResStatus, data: string}>} Server response
   */
  _sendSdoRequest(cmd, doObj, data = []) {
    /**
     * Check valid characters for hex input elements
     * @param {string} input - Input elements array
     * @returns {boolean} True if valid, false otherwise
     */
    const _validateAllInputs = (inputElements) => {
      let allValid = true;
      for (let i = 0; i < inputElements.length; i++) {
        if (!this._validateHexInput(inputElements[i])) {
          allValid = false;
          break;
        }
      }
      return allValid;
    };

    return new Promise((resolve, reject) => {
      if (!this.isConnected || !this.ws) {
        reject(new Error("未连接诊断仪"));
        return;
      }

      let id = null;
      let params = null;
      let request = null;
      if (cmd === SdoClientReqCmd.READ || cmd === SdoClientReqCmd.WRITE || cmd === SdoClientReqCmd.QWRITE) {
        id = doObj.id;
        params = {
          id: id,
          cmd: cmd,
          baud: parseInt(this.el.baudrate.value.trim(), 10),
          nodeid: 0,
          index: parseInt(doObj.index, 16),
          subindex: parseInt(doObj.subindex, 16),
          data: [...data],
        };
        request = {
          type: "sdo",
          params: params,
        };
      } else if (cmd === SdoClientReqCmd.START || cmd === SdoClientReqCmd.STOP) {
        id = 0;
        params = {
          id: id,
          cmd: cmd,
          baud: parseInt(this.el.baudrate.value.trim(), 10),
          nodeid: 0,
          index: 0,
          subindex: 0,
          data: [...data],
        };
        request = {
          type: "sdo",
          params: params,
        };
      } else if (cmd === SdoClientReqCmd.START_CAN_BRG || cmd === SdoClientReqCmd.STOP_CAN_BRG) {
        id = 0;
        params = {
          id: id,
          cmd: cmd,
          baud: parseInt(this.el.baudrate.value.trim(), 10),
          nodeid: 0,
          index: 0,
          subindex: 0,
          data: [...data],
        };
        request = {
          type: "sdo",
          params: params,
        };
      } else {
        reject(new Error(`无效的命令 (id=${id}, cmd=${cmd})`));
        return;
      }

      const timer = setTimeout(() => {
        this.pendingSdoRequests.delete(id);
        reject(new Error(`请求超时 (id=${id}, cmd=${cmd})`));
      }, this.sdoRequestTimeout);

      this.pendingSdoRequests.set(id, { resolve, reject, timer });

      const ok = this._sendWsJsonMsg(request);

      if (cmd === SdoClientReqCmd.START_CAN_BRG) {
        this._scrollToMessageSection();
      }

      if (!ok) {
        clearTimeout(timer);
        this.pendingSdoRequests.delete(id);
        reject(new Error(`发送消息失败 (id=${id}, cmd=${cmd})`));
      }
    });
  }

  /**
   * Resolve a pending SDO request by matching response id
   * @param {string|number} rawId - Response id (hex string like "0x00000001" or decimal number)
   * @param {string|number} rawStatus - Status code (string like "0x00" or decimal number), 0: ok, else: error
   * @param {string} rawData - Value string (hex string like "0x00000001")
   * @returns {boolean} True if matched, false otherwise
   */
  _resolveSdoResponse(rawId, rawStatus, rawData) {
    const id = parseNumber(rawId);
    const status = parseNumber(rawStatus);

    if (id === null || status === null) {
      return false;
    }

    if (status == SdoClientResStatus.CANBRGAUTOSTOP) {
      this._stopRecord();
      this.isCanBrgRunning = false;
      this._updateButtons();
      const msg = `CAN Bridge 发生错误自动停止，请重启诊断仪`;
      this._addMessage(msg, "error");
      alert(msg);
    }

    const pending = this.pendingSdoRequests.get(id);
    if (!pending) return false;

    clearTimeout(pending.timer);
    this.pendingSdoRequests.delete(id);
    pending.resolve({ status, data: rawData });
    return true;
  }

  // ============================================================
  //  CAN record
  // ============================================================

  _startFrameCountRefreshTimer(record) {
    this._stopFrameCountRefreshTimer();
    this.frameCountRefreshTimer = setInterval(() => {
      if (record.status !== "recording") return;
      if (record.countTd) {
        record.countTd.textContent = String(record.frames.length);
      }
    }, this.frameCountRefreshInterval);
  }

  _stopFrameCountRefreshTimer() {
    if (this.frameCountRefreshTimer) {
      clearInterval(this.frameCountRefreshTimer);
      this.frameCountRefreshTimer = null;
    }
  }

  _startRecord() {
    const startTime = Date.now();
    while (this.canRecordsCache.has(startTime)) startTime++;
    const record = {
      startTime,
      stopTime: null,
      status: "recording",
      frames: [],
    };
    this.canRecordsCache.set(startTime, record);
    this.activeRecordKey = startTime;
    this._appendRecordRow(record);
    this._startFrameCountRefreshTimer(record);
    this._addMessage(`开始记录 ${this._formatAlarmTime(startTime)}`, "info");
  }

  _stopRecord() {
    if (this.activeRecordKey == null) return;
    const record = this.canRecordsCache.get(this.activeRecordKey);
    if (record) {
      record.stopTime = Date.now();
      record.status = "stopped";
      this._updateRecordRow(record);
      this._addMessage(`停止记录 ${this._formatAlarmTime(record.startTime)}，共 ${record.frames.length} 帧`, "success");
    }
    this._stopFrameCountRefreshTimer();
    this.activeRecordKey = null;
  }

  _appendRecordRow(record) {
    const tbody = this.el.canrecTableBody;
    if (!tbody) return;

    const tr = document.createElement("tr");
    tr.className = "alarm-item-row";
    tr.dataset.key = record.startTime;

    const startTd = document.createElement("td");
    startTd.textContent = this._formatAlarmTime(record.startTime);
    tr.appendChild(startTd);

    const endTd = document.createElement("td");
    endTd.textContent = "—";
    tr.appendChild(endTd);

    const countTd = document.createElement("td");
    countTd.textContent = "0";
    tr.appendChild(countTd);

    bindTapEvents(tr, {
      onDoubleClick: () => this._openRecordDetail(record.startTime),
      onLongPress: () => this._openRecordDetail(record.startTime),
    });

    tbody.appendChild(tr);
    record.tr = tr;
    record.endTd = endTd;
    record.countTd = countTd;
  }

  _updateRecordRow(record) {
    if (!record.tr) return;
    record.endTd.textContent = record.stopTime != null ? this._formatAlarmTime(record.stopTime) : "—";
    record.countTd.textContent = String(record.frames.length);
  }

  /**
   * Decode the received CAN frame and update the real-time data of the live alarm
   * (only update the message group corresponding to the frame)
   * @param {object} frame - CAN frame
   * @property {number} frame.ff - FF bit (0: standard frame, 1: extended frame)
   * @property {number} [frame.rtr] - RTR bit(0: data frame, 1: remote frame)
   * @property {number} [frame.dlc] - Data length code (0-8)
   * @property {number} frame.id - CAN identifier
   * @property {Buffer|Uint8Array} [frame.data] - Payload data
   */
  _updateLiveData(frame) {
    if (this.activeRecordKey == null) return;

    const record = this.canRecordsCache.get(this.activeRecordKey);
    if (!record) return;

    if (record.frames.length >= this.canRecordMaxFrames) {
      this._stopRecord();
      this._stopCanBrg().then(() => {
        this.isCanBrgRunning = false;
        this._updateButtons();
      });
      const msg = `记录 ${this._formatAlarmTime(record.startTime)} 已达上限 ${this.canRecordMaxFrames} 帧，自动停止`;
      this._addMessage(msg, "warning");
      alert(msg);
      return;
    }

    record.frames.push({
      ts: Date.now(),
      ff: frame.ff,
      rtr: frame.rtr,
      dlc: frame.dlc,
      id: frame.id,
      data: frame.data ? frame.data.slice() : [],
    });
  }

  _openRecordDetail(key) {
    const record = this.canRecordsCache.get(key);
    if (!record) return;
    this.editingRecordKey = key;

    this.el.canrecDetailStart.textContent = this._formatAlarmTime(record.startTime);
    this.el.canrecDetailEnd.textContent = record.stopTime != null ? this._formatAlarmTime(record.stopTime) : "—";
    this.el.canrecDetailCount.textContent = String(record.frames.length);
    this.el.canrecDetailStatus.textContent = record.status === "recording" ? "记录中" : "已停止";
    this.el.canrecDetailExportBtn.disabled = record.status === "recording";
    this.el.canrecDetailDeleteBtn.disabled = record.status === "recording";

    this._setBackgroundScroll(false);
    this.el.canrecDetailOverlay.classList.add("active");
  }

  _closeRecordDetail() {
    this._setBackgroundScroll(true);
    const info = this.el.canrecDetailOverlay.querySelector(".alarm-detail-info");
    if (info) info.scrollTop = 0;
    this.el.canrecDetailOverlay.classList.remove("active");
    this.editingRecordKey = null;
  }

  _showCanrecTableEmpty() {
    const tbody = this.el.canrecTableBody;
    if (!tbody) return;
    if (tbody.children.length > 0) return;

    const tr = document.createElement("tr");
    const td = document.createElement("td");
    td.colSpan = 3;
    td.className = "canrec-table-empty";
    td.textContent = "暂无记录";
    tr.appendChild(td);
    tbody.appendChild(tr);
  }

  /**
   * Delete the currently edited record
   */
  _deleteRecord() {
    const key = this.editingRecordKey;
    if (key == null) return;

    const record = this.canRecordsCache.get(key);
    if (!record) {
      this._closeRecordDetail();
      return;
    }

    if (record.status === "recording") {
      alert("记录进行中，请先停止后再删除");
      return;
    }

    if (!confirm(`确定删除记录 ${this._formatAlarmTime(record.startTime)} 吗？`)) {
      return;
    }

    // Remove table row
    if (record.tr && record.tr.parentElement) {
      record.tr.parentElement.removeChild(record.tr);
    }

    // Remove from cache
    this.canRecordsCache.delete(key);

    // If no records left, show empty row
    this._showCanrecTableEmpty();

    this._addMessage(`删除记录 ${this._formatAlarmTime(record.startTime)}`, "info");

    this._closeRecordDetail();
  }

  _formatFileTs(ts) {
    const d = new Date(ts);
    const pad = (n) => String(n).padStart(2, "0");
    return `${d.getFullYear()}${pad(d.getMonth() + 1)}${pad(d.getDate())}_${pad(d.getHours())}${pad(d.getMinutes())}${pad(d.getSeconds())}`;
  }

  /**
   * Export history alarms to an Excel file
   */
  _exportRecordAsc() {
    const key = this.editingRecordKey;
    if (key == null) return;
    const record = this.canRecordsCache.get(key);
    if (!record || record.frames.length === 0) {
      alert("该记录没有帧可导出");
      return;
    }

    const baseTime = record.startTime;
    const lines = [];

    const pad = (n, w = 2) => String(n).padStart(w, "0");
    const hex2 = (b) => b.toString(16).toUpperCase().padStart(2, "0");

    // 头部
    const d = new Date(baseTime);
    const weekdays = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"];
    const months = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];
    const dateStr = `${weekdays[d.getDay()]} ${months[d.getMonth()]} ${pad(d.getDate())} ${pad(d.getHours())}:${pad(d.getMinutes())}:${pad(d.getSeconds())} ${d.getFullYear()}`;

    lines.push(`date ${dateStr}`);
    lines.push("base hex  timestamps absolute");
    lines.push("internal events logged");
    lines.push("// version 13.0.0");
    lines.push("// Generated by Eco Tool Suit");
    lines.push("Begin Triggerblock");
    lines.push(" 0.000000 Start of measurement");

    for (const f of record.frames) {
      const t = ((f.ts - baseTime) / 1000).toFixed(6);
      const isExt = f.ff === 1;
      const idStr =
        (f.id & 0x1fffffff)
          .toString(16)
          .toUpperCase()
          .padStart(isExt ? 8 : 3, "0") + (isExt ? "x" : "");

      if (f.rtr === 1) {
        lines.push(` ${t} 1  ${idStr}  Rx   r ${f.dlc}`);
      } else {
        const dataPart = f.dlc > 0 ? " " + f.data.map(hex2).join(" ") : "";
        lines.push(` ${t} 1  ${idStr}  Rx   d ${f.dlc}${dataPart}`);
      }
    }

    lines.push("End TriggerBlock");

    const content = lines.join("\r\n");
    const blob = new Blob([content], { type: "text/plain;charset=utf-8" });

    const fileName = `canrec_${this._formatFileTs(record.stopTime)}.asc`;

    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = fileName;
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    URL.revokeObjectURL(url);

    this._addMessage(`记录 ${this._formatAlarmTime(record.startTime)} 已导出: ${fileName}`, "success");
  }

  /**
   * Format alarm time to string
   * @param {number} ts - Timestamp
   */
  _formatAlarmTime(ts) {
    return new Date(ts).toLocaleString("zh-CN", {
      year: "numeric",
      month: "2-digit",
      day: "2-digit",
      hour: "2-digit",
      minute: "2-digit",
      second: "2-digit",
      hour12: false,
    });
  }

  /**
   * Start CAN bridge
   * @async
   * @return {boolean} True if success, false otherwise
   */
  async _startCanBrg() {
    try {
      const resp = await this._sendSdoRequest(SdoClientReqCmd.START_CAN_BRG, null, []);
      if (resp.status === SdoClientResStatus.OK) {
        this._addMessage(`启动 CAN Bridge 成功`, "success");
        return true;
      } else if (resp.status === SdoClientResStatus.CANBRGHASRUN) {
        this._addMessage(`已有 CAN Bridge 运行，若要重新配置参数，请断开后重试 (status=${resp.status})`, "warning");
        alert("已有 CAN Bridge 运行，若要重新配置参数，请断开后重试");
        return true;
      } else {
        this._addMessage(`启动 CAN Bridge 失败 (status=${resp.status})`, "error");
        return false;
      }
    } catch (e) {
      this._addMessage("启动 CAN Bridge 异常: " + e.message, "error");
      console.error("启动 CAN Bridge 异常:", e);
      return false;
    }
  }

  /**
   * Stop CAN bridge
   * @async
   * @return {boolean} True if success, false otherwise
   */
  async _stopCanBrg() {
    try {
      const resp = await this._sendSdoRequest(SdoClientReqCmd.STOP_CAN_BRG, null, []);
      if (resp.status === SdoClientResStatus.OK) {
        this._addMessage(`停止 CAN Bridge 成功`, "success");
        return true;
      } else {
        this._addMessage(`停止 CAN Bridge 失败 (status=${resp.status})`, "error");
        return false;
      }
    } catch (e) {
      this._addMessage("停止 CAN Bridge 异常: " + e.message, "error");
      console.error("停止 CAN Bridge 异常:", e);
      return false;
    }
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
   * Update buttons status
   */
  _updateButtons() {
    let conn = this.isConnected;
    let paramDisabled = !conn;

    this.el.connectBtn.disabled = conn || this.isConnecting;
    this.el.disconnectBtn.disabled = !conn;

    this.el.baudrate.disabled = paramDisabled || this.isCanBrgRunning;

    this.el.canrecStartBtn.disabled = this.isCanBrgRunning || !conn;
    this.el.canrecStopBtn.disabled = !this.isCanBrgRunning || !conn;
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

  /**
   * Flash the CAN RX indicator once, throttled
   */
  _flashCanRxIndicator() {
    const el = this.el.canRxIndicator;
    const now = performance.now();
    if (now - this.canRxIndicatorLastFlashTime < this.canRxIndicatorFlashInterval) return;
    this.canRxIndicatorLastFlashTime = now;

    el.classList.remove("flash");
    void el.offsetWidth;
    el.classList.add("flash");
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

/**
 * Initialize the controller
 */
function initController() {
  const controller = Controller.init();
  controller.connect(true);
  window.controller = controller;
}

// Initialize the controller when the DOM is ready
if (document.readyState === "loading") {
  document.addEventListener("DOMContentLoaded", initController);
} else {
  initController();
}
