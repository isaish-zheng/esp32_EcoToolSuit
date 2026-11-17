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
};

/**
 * File browser allowed selecting file type enum
 */
const BrowserFileType = {
  NONE: { name: "NONE", value: 0, extension: "", isAllowMultiple: false, extensions: [] },
  ALARM: { name: "ALARM", value: 1, extension: "XLSX", isAllowMultiple: false, extensions: [".xlsx"] },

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
   * Check if the file type is ALARM
   * @param {Object} type - BrowserFileType enum item
   * @returns {boolean} True if the file type is ALARM, otherwise false
   */
  isAlarm(type) {
    return type === this.ALARM;
  },
};

/**
 * Get the base name of a file path
 * @param {string} path - File path
 * @returns {string} Base name of the file path
 * @note For example, getBaseName('/filemanager/xxx.sdo?t=123') returns 'xxx.sdo'
 */
function getBaseName(path) {
  if (!path) return "";
  // Remove the part after ? and #
  const clean = String(path).split(/[?#]/)[0];
  // Take the part after the last '/'
  return clean.split("/").pop();
}

/**
 * Check if a string is a number
 * @param {string} s - String to check
 * @returns {boolean} True if the string is a number, false otherwise
 */
function isNumber(s) {
  if (s === null || s === undefined || s === "") return false;
  const num = Number(s);
  return !Number.isNaN(num) && Number.isFinite(num);
}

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
 * Convert value to string, trim and uppercase
 * @param {string|number} v - Value to convert
 * @returns {string} Converted string
 */
function toUpperStr(v) {
  if (v === null || v === undefined) return "";
  return String(v).trim().toUpperCase();
}

/**
 * Format hexadecimal string without 0x prefix, padding leading zeros if necessary, then add 0x prefix
 * @param {string} v - hexadecimal string
 * @param {number} b - Byte length for padding, eg. 1 for BYTE, try pad 2 char width
 * @returns {string} 0x prefixed hexadecimal string
 */
function formatHexStr(v, b) {
  const s = toUpperStr(v);
  return "0x" + s.padStart(b * 2, "0");
}

/**
 * Format message ID: 8 chars for extended frame, 3 chars for standard frame
 * @param {number} rawId -  Raw CAN ID
 * @returns {string} Formatted ID
 */
function formatDbcMsgId(rawId) {
  // The 31st bit is 1 to indicate an extended frame
  const isExtended = (rawId & 0x80000000) !== 0;
  // Get the real ID by masking the flag bit
  const realId = rawId & 0x1fffffff;
  return realId
    .toString(16)
    .toUpperCase()
    .padStart(isExtended ? 8 : 3, "0");
}

/**
 * Parse an Excel file into a map of AlarmDataObject
 * @async
 * @param {ArrayBuffer} data - Excel file data
 * @param {string} assignedSheet - Name of the sheet to parse
 * @param {boolean} isStrictMatch - Whether to strictly match the sheet name
 * @returns {Map<number, Map<number, Object>>} Map of AlarmDataObject
 */
async function parseAlarmExcel(data, assignedSheet, isStrictMatch) {
  /**
   * Get the text value from an ExcelJS cell.
   * Handle merged cells, rich text, formula results, etc.
   * @param {ExcelJS.Cell} cell - ExcelJS cell object
   * @returns {string} Cell text value
   */
  function _getCellValue(cell) {
    if (!cell) return "";

    // If the cell is merged, get the value of the master cell (top-left cell)
    let targetCell = cell;
    if (cell.isMerged && cell.master) {
      targetCell = cell.master;
    }

    const value = targetCell.value;
    if (value === null || value === undefined) return "";

    // If the cell contains rich text, concatenate all text fragments
    if (typeof value === "object" && value.richText) {
      return value.richText.map((rt) => rt.text).join("");
    }

    // If the cell contains a formula, get the formula result
    if (typeof value === "object" && value.result !== undefined) {
      return String(value.result);
    }

    // If the cell contains a hyperlink, get the text
    if (typeof value === "object" && value.text !== undefined) {
      return String(value.text);
    }

    return String(value);
  }

  // Read the workbook from the file data
  if (typeof ExcelJS === "undefined") {
    throw new Error("ExcelJS 库加载失败，请刷新页面重试");
  }
  const workbook = new ExcelJS.Workbook();
  await workbook.xlsx.load(data);

  // Check if the specified sheet exists
  // const worksheet = workbook.getWorksheet(assignedSheet);

  let worksheet = null;
  workbook.eachSheet((sheet) => {
    if (isStrictMatch) {
      if (sheet.name === assignedSheet) {
        worksheet = sheet;
      }
    } else {
      if (!worksheet && sheet.name.toLowerCase().includes(assignedSheet.toLowerCase())) {
        worksheet = sheet;
      }
    }
  });

  if (!worksheet) {
    const msg = `未找到名称${isStrictMatch ? "为" : "含"} '${assignedSheet}' 的工作表`;
    console.warn(msg);
    throw new Error(msg);
  }

  // Get the first row of the worksheet as header
  const headerRow = worksheet.getRow(1);
  const header = [];
  const colCount = worksheet.columnCount;

  for (let c = 1; c <= colCount; c++) {
    header.push(_getCellValue(headerRow.getCell(c)).trim());
  }

  // Read all rows from the second row to the last row, and filter out empty rows
  const dataRows = [];
  const rowCount = worksheet.rowCount;

  for (let r = 2; r <= rowCount; r++) {
    const row = worksheet.getRow(r);
    const obj = {};
    let allEmpty = true;

    for (let c = 1; c <= colCount; c++) {
      const name = header[c - 1];
      if (!name) continue;

      const value = _getCellValue(row.getCell(c));
      obj[name] = value;

      if (value.trim() !== "") allEmpty = false;
    }

    // If the row is empty, skip it
    if (allEmpty) continue;

    // If the '功能名称' column is empty, skip the row
    if (String(obj["功能名称"] ?? "").trim() === "") continue;

    dataRows.push(obj);
  }

  // Generate a map of AlarmDataObject from the data rows
  const alarmMap = new Map();
  let msgMap = null;
  let lastRawCanId = -1;
  const isExtended = true;
  dataRows.forEach((row) => {
    const ps = parseNumber(formatHexStr(row["PDU特定域HEX"], 1)) & 0xff;
    const canId = (0x1cf3007c | (ps << 8)) >>> 0;
    const rawCanId = isExtended
      ? (canId | 0x80000000) >>> 0 // Convert to an unsigned number
      : canId;

    if (rawCanId !== lastRawCanId) {
      msgMap = new Map();
      alarmMap.set(rawCanId, msgMap);
      lastRawCanId = rawCanId;
    }

    const name = String(row["功能名称"]).trim();

    let byte = toUpperStr(row["数据位置"] ?? "").replace(/\s/g, "");
    byte = parseInt(byte.replace("BYTE", "")[0], 10);

    let bit = toUpperStr(row["数据位（bit）"] ?? "")
      .replace(/\s/g, "")
      .replace("BIT", "");
    if (isNumber(bit)) {
      bit = parseInt(bit, 10);
    }

    const code = toUpperStr(row["系统-故障码-自诊断"] ?? "").replace(/\s/g, "");

    msgMap.set((byte << 3) + bit, {
      name,
      rawCanId,
      canId,
      byte,
      bit,
      code,
      desc: "",
    });
  });

  return alarmMap;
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

      browserDiagAlarmFileBtn: document.getElementById("browserDiagAlarmFileBtn"),
      browserLocalAlarmFileBtn: document.getElementById("browserLocalAlarmFileBtn"),
      confirmedAlarmFileName: document.getElementById("confirmedAlarmFileName"),

      fileBrowserOverlay: document.getElementById("fileBrowserOverlay"),
      fileBrowserRootBtn: document.getElementById("fileBrowserRootBtn"),
      fileBrowserCloseBtn: document.getElementById("fileBrowserCloseBtn"),
      fileBrowserTitle: document.getElementById("fileBrowserTitle"),
      fileBrowserPath: document.getElementById("fileBrowserPath"),
      fileBrowserList: document.getElementById("fileBrowserList"),
      fileBrowserConfirmBtn: document.getElementById("fileBrowserConfirmBtn"),
      fileBrowserCancelBtn: document.getElementById("fileBrowserCancelBtn"),

      alarmDataSection: document.getElementById("alarmDataSection"),
      alarmTableBody: document.getElementById("alarmTableBody"),
      alarmStartBtn: document.getElementById("alarmStartBtn"),
      alarmStopBtn: document.getElementById("alarmStopBtn"),

      alarmDetailOverlay: document.getElementById("alarmDetailOverlay"),
      alarmDetailCloseBtn: document.getElementById("alarmDetailCloseBtn"),
      alarmDetailCode: document.getElementById("alarmDetailCode"),
      alarmDetailName: document.getElementById("alarmDetailName"),
      alarmDetailCanId: document.getElementById("alarmDetailCanId"),
      alarmDetailByte: document.getElementById("alarmDetailByte"),
      alarmDetailBit: document.getElementById("alarmDetailBit"),
      alarmDetailLevel: document.getElementById("alarmDetailLevel"),
      alarmDetailSolution: document.getElementById("alarmDetailSolution"),

      sideButton: document.getElementById("sideButton"),
      sidePanel: document.getElementById("sidePanel"),
      sidePanelMenuBtn: document.getElementById("sidePanelMenuBtn"),
      sidePanelCloseBtn: document.getElementById("sidePanelCloseBtn"),
      sidePanelTbody: document.getElementById("sidePanelTbody"),
      exportHistoryBtn: document.getElementById("exportHistoryBtn"),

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

    this.browserAllowedFileType = BrowserFileType.NONE; //  Allowed selecting file type
    this.browserCurrentPath = "/"; // Current browser path
    this.browserFiles = []; // File object list for current browser path from server
    this.browserSelectedFile = null; // Selected file in browser
    this.browserConfirmedAlarmFile = null; // Confirmed ALARM file in browser

    this.alarmMap = new Map(); // AlarmDataObject map: canId -> Map<position, alarmObj>
    this.liveAlarmsCache = new Map(); // key -> { alarmObj, arriveTime, lastTime, timeoutTimer,
    //                                            tr, lastTd, historySeq, }
    this.liveAlarmTimeout = 3000; // Timeout for remove live alarms, in milliseconds
    this.pendingSdoRequests = new Map(); // Pending SDO requests: id -> { resolve, reject, timer }
    this.sdoRequestTimeout = 3000; // SDO request timeout, in milliseconds

    this.isSidePanelOpen = false; // Whether the side panel is open
    this.isSideButtonDragging = false; // Whether the side button is being dragged
    this.isSideButtonMoved = false; // Whether the side button has been moved
    this.sideButtonTop = null; // Side button top position
    this.sideButtonDragStartY = 0; // Side button drag start Y position
    this.sideButtonStartTop = 0; // Side button start top position

    this.historyAlarmsCache = new Map(); // seq -> { seq, code, name, arriveTime, leaveTime
    //                                               tr, leaveTd,}
    this.historyAlarmSeq = 0; // History alarm sequence number, starting from 1
    this.historyAlarmMaxRows = 10000; // Maximum history alarm rows
    this.historyAlarmDeleteBatch = 1000; // History alarm delete batch size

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

    this.el.browserLocalAlarmFileBtn.addEventListener("click", () => this._openLocalFileBrowser(BrowserFileType.ALARM));
    this.el.browserDiagAlarmFileBtn.addEventListener("click", () => this._openDiagFileBrowser(BrowserFileType.ALARM));

    this.el.clearMsgBtn.addEventListener("click", () => this.clearMessages());
    this.el.canRxIndicator.addEventListener("animationend", () => {
      this.el.canRxIndicator.classList.remove("flash");
    });

    this.el.fileBrowserCloseBtn.addEventListener("click", () => this._closeDiagFileBrowser(false));
    this.el.fileBrowserCancelBtn.addEventListener("click", () => this._closeDiagFileBrowser(false));
    this.el.fileBrowserConfirmBtn.addEventListener("click", () => this._confirmDiagFileBrowser());
    this.el.fileBrowserOverlay.addEventListener("click", (e) => {
      if (e.target === this.el.fileBrowserOverlay) this._closeDiagFileBrowser(false);
    });

    this.el.fileBrowserRootBtn.addEventListener("click", () => {
      this.browserCurrentPath = "/";
      this._updateDiagBrowserCurrentPath(null);
      this._loadDiagFileList();
    });

    /* Live alarm */
    this.el.alarmStartBtn.addEventListener("click", async () => {
      const ok = await this._startCanBrg();
      if (ok) {
        this.isCanBrgRunning = true;
        this._updateButtons();
      }
    });
    this.el.alarmStopBtn.addEventListener("click", async () => {
      const ok = await this._stopCanBrg();
      if (ok) {
        this.isCanBrgRunning = false;
        this._updateButtons();
      }
    });

    /* Alarm detail window */
    this.el.alarmDetailCloseBtn.addEventListener("click", () => this._closeAlarmDetailWindow());
    this.el.alarmDetailOverlay.addEventListener("click", (e) => {
      if (e.target === this.el.alarmDetailOverlay) this._closeAlarmDetailWindow();
    });

    /* Side button and side panel */
    this._bindSideButtonAndPanelEvents();
  }

  /**
   * Bind side button and side panel events
   * - Side button can be dragged up and down
   * - Click the side button to open/close the side panel,
   *   align the top of the side panel with the current position of the button
   * - When the side panel is open, drag the button: the side panel synchronizes the movement
   */
  _bindSideButtonAndPanelEvents() {
    const btn = this.el.sideButton;
    const panel = this.el.sidePanel;
    if (!btn || !panel) return;

    /* After the page loads, change the side button's positioning from top: 50% with transform to
               using a specific top pixel value, and record its initial position. */
    const _initBtnPos = () => {
      const rect = btn.getBoundingClientRect();
      btn.style.transform = "none";
      btn.style.top = rect.top + "px";
      this.sideButtonTop = rect.top;
    };
    requestAnimationFrame(_initBtnPos);

    /* Make the side panel's top follow the side button's position,
               and keep the panel within the viewport. */
    const _syncPanelTop = () => {
      if (!this.isSidePanelOpen) return;
      const btnRect = btn.getBoundingClientRect();
      const panelH = panel.offsetHeight;
      let top = btnRect.top;
      const maxTop = window.innerHeight - panelH;
      top = Math.min(Math.max(0, top), Math.max(0, maxTop));
      panel.style.top = top + "px";
    };

    /* Toggle side panel display state */
    const _togglePanel = () => {
      this.isSidePanelOpen = !this.isSidePanelOpen;
      if (this.isSidePanelOpen) {
        panel.classList.add("active");
        requestAnimationFrame(() => {
          _syncPanelTop();
        });
      } else {
        panel.classList.remove("active");
      }
    };

    /* Bind the click event of the close button in the side panel */
    if (this.el.sidePanelCloseBtn) {
      this.el.sidePanelCloseBtn.addEventListener("click", (e) => {
        e.stopPropagation();
        this.isSidePanelOpen = false;
        panel.classList.remove("active");
      });
    }

    /* Respond to side button drag start event */
    const _onDragStart = (e) => {
      /* Only responds to the left mouse button */
      if (e.type === "mousedown" && e.button !== 0) return;

      const rect = btn.getBoundingClientRect();
      btn.style.transform = "none";
      btn.style.top = rect.top + "px";
      this.sideButtonTop = rect.top;

      this.sideButtonDragStartY = e.touches ? e.touches[0].clientY : e.clientY;
      this.sideButtonStartTop = rect.top;
      this.isSideButtonDragging = true;
      this.isSideButtonMoved = false;
      btn.classList.add("dragging");
      e.preventDefault();
    };

    /* Respond to side button drag event */
    const _onDragMove = (e) => {
      if (!this.isSideButtonDragging) return;

      const clientY = e.touches ? e.touches[0].clientY : e.clientY;
      let top = this.sideButtonStartTop + (clientY - this.sideButtonDragStartY);

      const h = btn.offsetHeight;
      const maxTop = window.innerHeight - h;
      top = Math.min(Math.max(0, top), Math.max(0, maxTop));

      if (Math.abs(top - this.sideButtonStartTop) > 3) {
        this.isSideButtonMoved = true;
      }

      btn.style.top = top + "px";
      this.sideButtonTop = top;

      _syncPanelTop();

      e.preventDefault();
    };

    /* Respond to side button drag end event */
    const _onDragEnd = () => {
      if (!this.isSideButtonDragging) return;

      this.isSideButtonDragging = false;
      btn.classList.remove("dragging");
      setTimeout(() => {
        this.isSideButtonMoved = false;
      }, 0);
    };

    /* Bind the click event of the side button */
    btn.addEventListener("click", (e) => {
      if (this.isSideButtonMoved) {
        this.isSideButtonMoved = false;
        return;
      }
      _togglePanel();
    });

    /* Bind the drag events of the side button */
    btn.addEventListener("pointerdown", _onDragStart);
    document.addEventListener("pointermove", _onDragMove);
    document.addEventListener("pointerup", _onDragEnd);
    // btn.addEventListener('touchstart', _onDragStart, { passive: false });
    // document.addEventListener('touchmove', _onDragMove, { passive: false });
    // document.addEventListener('touchend', _onDragEnd);
    // document.addEventListener('touchcancel', _onDragEnd);

    /* Bind the window resize event */
    window.addEventListener("resize", () => {
      if (this.sideButtonTop !== null) {
        const h = btn.offsetHeight;
        const maxTop = window.innerHeight - h;
        const top = Math.min(this.sideButtonTop, Math.max(0, maxTop));
        btn.style.top = top + "px";
        this.sideButtonTop = top;
      }
      _syncPanelTop();
    });

    /* Bind the export button event */
    this.el.exportHistoryBtn.addEventListener("click", () => this._exportHistoryAlarms());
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
      return proto + this.host + "/WebSocket/alarm?token=" + _getToken();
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
    await this._stopCanBrg();
    this._closeWebSocket();
    this.isManualDisconnect = true;
    this.browserConfirmedAlarmFile = null;
    this._UpdateConfirmedAlarmFileName(null);
    this.el.alarmDataSection.style.display = "none";
    this._setConnectStatus("disconnected", "已断开");
    this._addMessage("断开连接", "info");
    this._clearAllLiveAlarms();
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

  // ============================================================
  //  File browser
  // ============================================================

  /**
   * Handle selected ALARM file from local file browser
   * @async
   * @param {File} file - The selected ALARM file object
   */
  async _handleLocalAlarmFile(file) {
    if (!file) return;

    this.browserConfirmedAlarmFile = file.name;
    this._UpdateConfirmedAlarmFileName(file.name);
    this._addMessage("已选择本设备文件: " + this.browserConfirmedAlarmFile, "success");

    const data = await file.arrayBuffer();
    await this._parseAlarmFile(data);
  }

  /**
   * Handle selected ALARM file from diagnostic device file browser
   * @async
   * @param {string} filePath - The selected ALARM file path
   */
  async _handleDiagAlarmFile(filePath) {
    if (!filePath) return;

    const url = this.urlPrefix + "/filemanager" + filePath;
    const response = await fetch(url);

    if (!response.ok) {
      throw new Error(response.status + " " + response.statusText);
    }

    const data = await response.arrayBuffer();
    await this._parseAlarmFile(data);
  }

  /**
   * Parse ALARM file, then render the ALARM table.
   * @async
   * @param {ArrayBuffer} [data] - The ALARM file data
   */
  async _parseAlarmFile(data) {
    try {
      const alarmMap = await parseAlarmExcel(data, "诊断", true);
      if (!alarmMap || alarmMap.size === 0) {
        throw new Error("未找到有效的报警对象");
      }

      console.log(alarmMap);

      this.alarmMap = alarmMap;
      this._clearAllLiveAlarms();
      this.historyAlarmsCache.clear();
      this.historyAlarmSeq = 0;
      this._renderHistoryAlarmTable();
      this.el.alarmDataSection.style.display = "block";
      this._showLiveAlarmEmpty();

      this._addMessage(`解析成功，共 ${alarmMap.size} 组`, "success");

      this._updateButtons();
      const ok = await this._startCanBrg();
      if (ok) {
        this.isCanBrgRunning = true;
        this._updateButtons();
      } else {
        this.isCanBrgRunning = false;
        this._updateButtons();
      }
    } catch (err) {
      this._addMessage(err.message, "error");
      alert(err.message);
    }
  }

  /**
   * Open local file browser
   * @param {BrowserFileType} fileType - Allowed selecting file type, just ALARM
   */
  _openLocalFileBrowser(fileType) {
    if (!BrowserFileType.isAlarm(fileType)) {
      alert(`文件浏览器暂不支持打开 ${fileType.extension}`);
      return;
    }

    this.browserAllowedFileType = fileType;

    const input = document.createElement("input");
    input.type = "file";
    input.accept = fileType.extensions.join(",");
    input.multiple = fileType.isAllowMultiple;
    input.onchange = (e) => {
      const files = Array.from(e.target.files);
      if (files.length === 0) return;
      const invalid = files.find(
        (f) => !fileType.extensions.some((ext) => f.name.toLowerCase().endsWith(ext.toLowerCase())),
      );
      if (invalid) {
        alert(`请勿选择非 ${fileType.extension} 文件`);
        return;
      }

      if (BrowserFileType.isAlarm(fileType)) {
        this._handleLocalAlarmFile(files[0]);
      }
    };
    input.click();
  }

  /**
   * Open diagnostic device file browser
   * @param {BrowserFileType} fileType - Allowed selecting file type, just ALARM
   */
  _openDiagFileBrowser(fileType) {
    if (!BrowserFileType.isAlarm(fileType)) {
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
      this.browserConfirmedAlarmFile = null;
      this._UpdateConfirmedAlarmFileName(null);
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

    if (BrowserFileType.isAlarm(this.browserAllowedFileType)) {
      this.browserConfirmedAlarmFile = this.browserSelectedFile;
      this._UpdateConfirmedAlarmFileName(this.browserSelectedFile);
      this._addMessage("已选择诊断仪文件: " + this.browserConfirmedAlarmFile, "success");
      this._closeDiagFileBrowser(false);
      this._handleDiagAlarmFile(this.browserConfirmedAlarmFile);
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

      if (
        cmd !== SdoClientReqCmd.STOP &&
        cmd !== SdoClientReqCmd.START_CAN_BRG &&
        cmd !== SdoClientReqCmd.STOP_CAN_BRG
      ) {
        if (!this.browserConfirmedAlarmFile) {
          reject(new Error("未选择文件"));
          return;
        }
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

    const pending = this.pendingSdoRequests.get(id);
    if (!pending) return false;

    clearTimeout(pending.timer);
    this.pendingSdoRequests.delete(id);
    pending.resolve({ status, data: rawData });
    return true;
  }

  // ============================================================
  //  ALARM
  // ============================================================

  /**
   * Open alarm detail window
   * @param {string} key - Live alarm key
   */
  _openAlarmDetailWindow(key) {
    const cache = this.liveAlarmsCache.get(key);
    if (!cache) {
      this._addMessage("该报警已结束，无法查看详情", "warning");
      return;
    }

    const { alarmObj, arriveTime, lastTime } = cache;

    this.el.alarmDetailCode.textContent = alarmObj.code ?? "-";
    this.el.alarmDetailName.textContent = alarmObj.name ?? "-";
    this.el.alarmDetailCanId.textContent = formatDbcMsgId(alarmObj.rawCanId);
    this.el.alarmDetailByte.textContent = alarmObj.byte ?? "-";
    this.el.alarmDetailBit.textContent = alarmObj.bit ?? "-";
    this.el.alarmDetailLevel.textContent = "-";
    this.el.alarmDetailSolution.textContent = "暂无";

    this._setBackgroundScroll(false);
    this.el.alarmDetailOverlay.classList.add("active");
  }

  /**
   * Close alarm detail window
   */
  _closeAlarmDetailWindow() {
    this._setBackgroundScroll(true);
    const info = this.el.alarmDetailOverlay.querySelector(".alarm-detail-info");
    if (info) info.scrollTop = 0;
    this.el.alarmDetailOverlay.classList.remove("active");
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
    const _getSetBits = (data, dlc) => {
      const positions = [];
      const len = Math.min(dlc, data.length);
      for (let byteIndex = 0; byteIndex < len; byteIndex++) {
        const byte = data[byteIndex];
        if (!byte) continue;
        for (let bit = 0; bit < 8; bit++) {
          if ((byte >> bit) & 1) {
            positions.push(byteIndex * 8 + bit);
          }
        }
      }
      return positions;
    };

    if (frame.rtr !== 0 || frame.dlc <= 0) return;
    if (this.alarmMap.size === 0) return;

    const msgRawId =
      frame.ff === 1
        ? (frame.id | 0x80000000) >>> 0 // Convert to an unsigned number
        : frame.id;

    const msgMap = this.alarmMap.get(msgRawId);
    if (!msgMap) return;

    const positions = _getSetBits(frame.data, frame.dlc);
    if (positions.length === 0) return;

    const now = Date.now();
    for (const position of positions) {
      const alarmObj = msgMap.get(position);
      if (!alarmObj) continue;

      const key = `${msgRawId}:${position}`;
      const cache = this.liveAlarmsCache.get(key);

      if (cache) {
        // Existed alarm, update the last time of the live alarm
        this._resetLiveAlarmTimeout(key);
        cache.lastTime = now;
        cache.lastTd.textContent = this._formatAlarmTime(cache.lastTime);
      } else {
        // New alarm: add to live alarm table
        const tbody = this.el.alarmTableBody;
        if (!tbody) return;

        // Remove the empty row if it exists
        const emptyTd = tbody.querySelector(".alarm-table-empty");
        if (emptyTd) emptyTd.parentElement.remove();

        const tr = document.createElement("tr");
        tr.className = "alarm-item-row alarm-row-new";
        tr.dataset.key = key;

        const codeTd = document.createElement("td");
        codeTd.textContent = alarmObj.code ?? "";
        tr.appendChild(codeTd);

        const nameTd = document.createElement("td");
        nameTd.textContent = alarmObj.name ?? "";
        tr.appendChild(nameTd);

        const arriveTd = document.createElement("td");
        arriveTd.textContent = this._formatAlarmTime(now);
        tr.appendChild(arriveTd);

        const lastTd = document.createElement("td");
        lastTd.textContent = this._formatAlarmTime(now);
        tr.appendChild(lastTd);

        /* Bind double-click / long-press to open alarm detail window */
        bindTapEvents(tr, {
          onDoubleClick: () => {
            this._openAlarmDetailWindow(key);
          },
          onLongPress: () => {
            this._openAlarmDetailWindow(key);
          },
        });

        tbody.appendChild(tr);

        const historySeq = this._addHistoryAlarm(alarmObj, now, null);

        const record = {
          alarmObj,
          arriveTime: now,
          lastTime: now,
          timeoutTimer: null,
          tr,
          lastTd,
          historySeq,
        };
        this.liveAlarmsCache.set(key, record);

        this._resetLiveAlarmTimeout(key);
      }
    }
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
   * Remove a live alarm by key
   * @param {string} key - Alarm key
   */
  _removeLiveAlarm(key) {
    const cache = this.liveAlarmsCache.get(key);
    if (!cache) return;
    if (cache.timeoutTimer) clearTimeout(cache.timeoutTimer);
    if (cache.tr.parentElement) cache.tr.parentElement.removeChild(cache.tr);
    this.liveAlarmsCache.delete(key);

    const hist = this.historyAlarmsCache.get(cache.historySeq);
    if (hist) {
      hist.leaveTime = cache.lastTime;
      if (hist.leaveTd) {
        hist.leaveTd.textContent = this._formatAlarmTime(hist.leaveTime);
      }
    }

    this._showLiveAlarmEmpty();
  }

  /**
   * Clear all live alarms
   */
  _clearAllLiveAlarms() {
    for (const key of Array.from(this.liveAlarmsCache.keys())) {
      this._removeLiveAlarm(key);
    }
    this._showLiveAlarmEmpty();
  }

  /**
   * Reset a live alarm timeout timer by key
   * @param {string} key - Alarm key
   */
  _resetLiveAlarmTimeout(key) {
    const cache = this.liveAlarmsCache.get(key);
    if (!cache) return;
    if (cache.timeoutTimer) clearTimeout(cache.timeoutTimer);
    cache.timeoutTimer = setTimeout(() => {
      this._removeLiveAlarm(key);
    }, this.liveAlarmTimeout);
  }

  /**
   * Show live alarm empty row
   */
  _showLiveAlarmEmpty() {
    const tbody = this.el.alarmTableBody;
    if (!tbody) return;
    if (tbody.children.length > 0) return;
    const tr = document.createElement("tr");
    const td = document.createElement("td");
    td.colSpan = 3;
    td.className = "alarm-table-empty";
    td.textContent = "暂无报警";
    tr.appendChild(td);
    tbody.appendChild(tr);
  }

  /**
   * Add a historical alarm
   * @param {Object} alarmObj - Alarm object
   * @param {number} arriveTime - Arrive time timestamp
   * @param {number|null} leaveTime - Leave time timestamp, null means the alarm is still live
   */
  _addHistoryAlarm(alarmObj, arriveTime, leaveTime) {
    this.historyAlarmSeq += 1;
    const seq = this.historyAlarmSeq;

    const record = {
      seq,
      code: alarmObj.code || "",
      name: alarmObj.name || "",
      arriveTime,
      leaveTime,
      tr: null,
      leaveTd: null,
    };

    this._appendHistoryAlarmRow(record);
    this.historyAlarmsCache.set(seq, record);

    // Remove oldest rows in batch when exceeding the upper limit
    const maxRows = this.historyAlarmMaxRows;
    const deleteBatch = this.historyAlarmDeleteBatch;
    if (this.historyAlarmsCache.size > maxRows) {
      const needDelete = Math.min(this.historyAlarmsCache.size - maxRows + deleteBatch, this.historyAlarmsCache.size);
      let deleted = 0;
      for (const [oldSeq, oldRecord] of this.historyAlarmsCache) {
        if (deleted >= needDelete) break;
        if (oldRecord.tr && oldRecord.tr.parentElement) {
          oldRecord.tr.parentElement.removeChild(oldRecord.tr);
        }
        this.historyAlarmsCache.delete(oldSeq);
        deleted++;
      }
    }

    return seq;
  }

  /**
   * Append a historical alarm row to the table, and refer to the element
   * @param {Object} h - Historical alarm object
   */
  _appendHistoryAlarmRow(h) {
    const tbody = this.el.sidePanelTbody;
    if (!tbody) return;

    const emptyTd = tbody.querySelector(".side-panel-empty");
    if (emptyTd) emptyTd.parentElement.remove();

    const tr = document.createElement("tr");
    tr.className = "side-panel-signal-row";

    const seqTd = document.createElement("td");
    seqTd.textContent = h.seq;
    tr.appendChild(seqTd);

    const codeTd = document.createElement("td");
    codeTd.textContent = h.code;
    tr.appendChild(codeTd);

    const nameTd = document.createElement("td");
    nameTd.textContent = h.name;
    tr.appendChild(nameTd);

    const arriveTd = document.createElement("td");
    arriveTd.textContent = this._formatAlarmTime(h.arriveTime);
    tr.appendChild(arriveTd);

    const leaveTd = document.createElement("td");
    leaveTd.textContent = h.leaveTime != null ? this._formatAlarmTime(h.leaveTime) : "—";
    tr.appendChild(leaveTd);

    tbody.appendChild(tr);

    h.tr = tr;
    h.leaveTd = leaveTd;
  }

  /**
   * Render whole history alarm table
   */
  _renderHistoryAlarmTable() {
    const tbody = this.el.sidePanelTbody;
    if (!tbody) return;
    tbody.innerHTML = "";

    if (this.historyAlarmsCache.size === 0) {
      const tr = document.createElement("tr");
      const emptyTd = document.createElement("td");
      tr.appendChild(emptyTd);
      const td = document.createElement("td");
      td.colSpan = 4;
      td.className = "side-panel-empty";
      td.textContent = "暂无历史报警";
      tr.appendChild(td);
      tbody.appendChild(tr);
      return;
    }

    for (const h of this.historyAlarmsCache.values()) {
      this._appendHistoryAlarmRow(h);
    }
  }

  /**
   * Export history alarms to an Excel file
   */
  async _exportHistoryAlarms() {
    if (!this.historyAlarmsCache || this.historyAlarmsCache.size === 0) {
      alert("暂无历史报警可导出");
      return;
    }

    if (typeof ExcelJS === "undefined") {
      alert("ExcelJS 库加载失败，请刷新页面重试");
      return;
    }

    try {
      const workbook = new ExcelJS.Workbook();
      const worksheet = workbook.addWorksheet("历史报警");

      worksheet.columns = [
        { header: "序号", key: "seq", width: 8 },
        { header: "故障码", key: "code", width: 16 },
        { header: "名称", key: "name", width: 32 },
        { header: "到达时间", key: "arriveTime", width: 22 },
        { header: "离开时间", key: "leaveTime", width: 22 },
      ];

      // Header style
      const headerRow = worksheet.getRow(1);
      headerRow.font = { bold: true };
      headerRow.alignment = { vertical: "middle", horizontal: "center" };
      headerRow.fill = {
        type: "pattern",
        pattern: "solid",
        fgColor: { argb: "FFE0E0E0" },
      };

      // Data rows
      for (const h of this.historyAlarmsCache.values()) {
        worksheet.addRow({
          seq: h.seq,
          code: h.code ?? "",
          name: h.name ?? "",
          arriveTime: this._formatAlarmTime(h.arriveTime),
          leaveTime: h.leaveTime != null ? this._formatAlarmTime(h.leaveTime) : "-",
        });
      }

      // Set auto wrap text, border
      worksheet.eachRow((row, rowNumber) => {
        row.alignment = { vertical: "middle", horizontal: "left", wrapText: true };
        row.eachCell((cell) => {
          cell.border = {
            top: { style: "thin" },
            left: { style: "thin" },
            bottom: { style: "thin" },
            right: { style: "thin" },
          };
        });
      });

      const buffer = await workbook.xlsx.writeBuffer();
      const blob = new Blob([buffer], {
        type: "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet",
      });

      // File name：history_alarm_YYYYMMDD_HHMMSS.xlsx
      const now = new Date();
      const pad = (n) => String(n).padStart(2, "0");
      const ts = `${now.getFullYear()}${pad(now.getMonth() + 1)}${pad(now.getDate())}_${pad(now.getHours())}${pad(now.getMinutes())}${pad(now.getSeconds())}`;
      const fileName = `history_alarm_${ts}.xlsx`;

      // Trigger "Save As" download
      const url = URL.createObjectURL(blob);
      const a = document.createElement("a");
      a.href = url;
      a.download = fileName;
      document.body.appendChild(a);
      a.click();
      document.body.removeChild(a);
      URL.revokeObjectURL(url);

      this._addMessage(`历史报警已导出: ${fileName}`, "success");
    } catch (e) {
      console.error("导出历史报警失败:", e);
      alert("导出失败: " + e.message);
    }
  }

  /**
   * Start CAN bridge
   * @async
   * @return {boolean} True if success, false otherwise
   */
  async _startCanBrg() {
    if (this.alarmMap.size === 0) {
      alert("请先选择 ALARM 文件");
      return false;
    }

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
   * Update the currently path shown in diagnostic device file browser
   * @param {string|null} path - Currently path; null will show '/'
   */
  _updateDiagBrowserCurrentPath(path) {
    const el = this.el.fileBrowserPath;
    const hasPath = path != null && String(path).trim() !== "";
    el.textContent = hasPath ? path : "/";
  }

  /**
   * Update the currently confirmed ALARM file name shown in the interface
   * @param {string|null} name - Name of the confirmed ALARM file; null if no file is confirmed, will show '未选择文件'
   */
  _UpdateConfirmedAlarmFileName(name) {
    const el = this.el.confirmedAlarmFileName;
    const hasFile = name != null && String(name).trim() !== "";
    el.textContent = hasFile ? name : "未选择文件";
    el.classList.toggle("selected", hasFile);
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

    this.el.browserDiagAlarmFileBtn.disabled = !conn;
    this.el.browserLocalAlarmFileBtn.disabled = !conn;

    this.el.alarmStartBtn.disabled = this.isCanBrgRunning;
    this.el.alarmStopBtn.disabled = !this.isCanBrgRunning;
    this.el.sideButton.classList.toggle("running", this.isCanBrgRunning);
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
