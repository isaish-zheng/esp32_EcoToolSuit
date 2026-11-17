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
  SDO: { name: "SDO", value: 1, extension: "XLSX", isAllowMultiple: false, extensions: [".xlsx"] },
  DBC: { name: "DBC", value: 2, extension: "DBC", isAllowMultiple: true, extensions: [".dbc"] },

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
   * Check if the file type is SDO
   * @param {Object} type - BrowserFileType enum item
   * @returns {boolean} True if the file type is SDO, otherwise false
   */
  isSdo(type) {
    return type === this.SDO;
  },

  /**
   * Check if the file type is DBC
   * @param {Object} type - BrowserFileType enum item
   * @returns {boolean} True if the file type is DBC, otherwise false
   */
  isDbc(type) {
    return type === this.DBC;
  },
};

/**
 * CANopen data type enum
 */
const CanopenDataType = {
  BOOL: { name: "BOOL", value: 0, category: "BOOL", size: 1, signed: false },
  BOOL_T: { name: "BOOL_T", value: 1, category: "BOOL", size: 1, signed: false },
  BOOLEAN: { name: "BOOLEAN", value: 2, category: "BOOL", size: 1, signed: false },

  BYTE: { name: "BYTE", value: 10, category: "BYTE", size: 1, signed: false },
  UINT8_T: { name: "UINT8_T", value: 11, category: "BYTE", size: 1, signed: false },
  INT8_T: { name: "INT8_T", value: 12, category: "BYTE", size: 1, signed: true },

  WORD: { name: "WORD", value: 20, category: "WORD", size: 2, signed: false },
  UINT16_T: { name: "UINT16_T", value: 21, category: "WORD", size: 2, signed: false },
  INT16_T: { name: "INT16_T", value: 22, category: "WORD", size: 2, signed: true },

  DWORD: { name: "DWORD", value: 30, category: "DWORD", size: 4, signed: false },
  UINT32_T: { name: "UINT32_T", value: 31, category: "DWORD", size: 4, signed: false },
  INT32_T: { name: "INT32_T", value: 32, category: "DWORD", size: 4, signed: true },
  INT: { name: "INT", value: 33, category: "DWORD", size: 4, signed: true },

  REAL: { name: "REAL", value: 40, category: "REAL", size: 4, signed: false },
  FLOAT: { name: "FLOAT", value: 41, category: "REAL", size: 4, signed: false },

  TIME: { name: "TIME", value: 50, category: "TIME", size: 4, signed: false },

  /**
   * Get the size of the data type in bytes by CanopenDataType enum item
   * @param {Object} type - CanopenDataType enum item
   * @returns {number} Size in bytes
   * @throws {TypeError}
   *     - Invalid input type in CanopenDataType
   */
  size(type) {
    if (["BOOL", "BOOL_T", "BOOLEAN", "BYTE", "UINT8_T", "INT8_T"].includes(type.name)) return 1;
    if (["WORD", "UINT16_T", "INT16_T"].includes(type.name)) return 2;
    if (["DWORD", "UINT32_T", "INT32_T", "INT", "REAL", "FLOAT", "TIME"].includes(type.name)) return 4;
    throw new TypeError(`Invalid input type in CanopenDataType: ${type.name}`);
  },

  /**
   * Create a CanopenDataType enum item by name or value
   * @param {string|number} v - Name or value of the CanopenDataType enum item
   * @returns {Object} CanopenDataType enum item
   * @throws {Error|TypeError}
   *     - Invalid input value in CanopenDataType
   *     - Invalid input name in CanopenDataType
   *     - Invalid input type in CanopenDataType
   */
  create(v) {
    if (typeof v === "number") {
      for (const key of Object.keys(this)) {
        const attr = this[key];
        if (attr && typeof attr === "object" && attr.value === v) {
          return attr;
        }
      }
      throw new Error(`Invalid input value in CanopenDataType: ${v}`);
    }
    if (typeof v === "string") {
      const key = v.trim().toUpperCase();
      if (this[key] && typeof this[key] === "object") {
        return this[key];
      }
      throw new Error(`Invalid input name in CanopenDataType: ${v}`);
    }
    throw new TypeError(`Invalid input type in CanopenDataType: ${v}`);
  },

  /**
   * Get the size of the data type in bytes by name
   * @param {string} v - Name of the CanopenDataType enum itemindex
   * @returns {number} Size in bytes
   * @throws {TypeError}
   *     - Invalid input type in CanopenDataType
   */
  getSize(v) {
    const name = String(v).trim().toUpperCase();
    if (["BOOL", "BOOL_T", "BOOLEAN", "BYTE", "UINT8_T", "INT8_T"].includes(name)) return 1;
    if (["WORD", "UINT16_T", "INT16_T"].includes(name)) return 2;
    if (["DWORD", "UINT32_T", "INT32_T", "INT", "REAL", "FLOAT", "TIME"].includes(name)) return 4;
    throw new TypeError(`Invalid input type in CanopenDataType: ${v}`);
  },
};

/**
 * CANopen service data object class
 */
class ServiceDataObject {
  /**
   * CANopen SDO entry constructor
   * @param {Object} [options={}] - 配置选项
   * @param {number|null} [options.id=null] - ID
   * @param {string|null} [options.name=null] - Function name
   * @param {string|null} [options.index=null] - Index, 0x prefixed hexadecimal string
   * @param {string|null} [options.subindex=null] - Sub index, 0x prefixed hexadecimal string
   * @param {Object|null} [options.dataType=null] - Data type(CanopenDataType enum item)
   * @param {string|null} [options.dataPosition=null] - Byte position, eg. BYTE0-BYTE1
   * @param {number|null} [options.dataBit=null] - Bit position, valid for BOOL type only, eg. 0
   * @param {number|null} [options.factor=null] - Factor
   * @param {number|null} [options.offset=null] - Offset
   * @param {string|null} [options.dataRange=null] - Data range, eg. 0-5000
   * @param {Array<string>|null} [options.permission=null] - Permission, eg. ["R", "W", "QW"]
   * @param {string|null} [options.unit=null] - Unit
   * @param {string|null} [options.note=null] - Note
   * @param {string|null} [options.value=null] - Physical value
   * @param {string|null} [options.data=null] - Raw data, 0x prefixed hexadecimal string
   */
  constructor({
    id = null,
    name = null,
    index = null,
    subindex = null,
    dataType = null,
    dataPosition = null,
    dataBit = null,
    factor = null,
    offset = null,
    dataRange = null,
    permission = null,
    unit = null,
    note = null,
    value = null,
    data = null,
  } = {}) {
    this.id = id;
    this.name = name;
    this.index = index;
    this.subindex = subindex;
    this.dataType = dataType;

    // optional
    this.dataPosition = dataPosition;
    this.dataBit = dataBit;
    this.factor = factor;
    this.offset = offset;
    this.dataRange = dataRange;
    this.permission = permission;
    this.unit = unit;
    this.note = note;

    // custom
    this.value = value;
    this.data = data;
  }
}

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
 * Format data bytes to a hexadecimal string with a space between bytes.
 * For example, [0x12, 0x34, 0x56] will be formatted as "12 34 56".
 * @param {Uint8Array|number[]} data - Data bytes
 * @returns {string} Formatted string
 */
function formatBytes2Hex(data) {
  if (!data) return "";
  const len = data.length;
  const parts = new Array(len);
  for (let i = 0; i < len; i++) {
    parts[i] = data[i].toString(16).toUpperCase().padStart(2, "0");
  }
  return parts.join(" ");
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
 * Convert a number or hex string to a byte array
 * support:
 *   - Positive/negative integers (signed)
 *   - Floating point numbers (4 bytes REAL)
 *   - Hexadecimal strings (unsigned)
 * @param {number|string} num - Number or hex string
 * @param {number} [byteLen=4] - Byte length of the result array, 1、2、4
 * @param {boolean} [le=true] - Whether to use little-endian order
 * @param {boolean} [signed=false] - Whether the number is signed, valid only for integer
 * @param {boolean} [float=false] - Whether the number is a floating point number, valid only for 4 bytes
 * @returns {Uint8Array} Byte array
 * @throws {Error|TypeError} If the input is invalid or the byte length is not supported
 */
function toBytes(num, byteLen = 4, le = true, signed = false, float = false) {
  let val;

  if (typeof num === "string") {
    const trimmed = num.trim();
    if (/^(0x|0X)?[0-9a-fA-F]+$/.test(trimmed)) {
      val = parseInt(trimmed, 16);
      signed = false;
      float = false;
    } else {
      throw new Error(`无效的 16 进制字符串: ${num}`);
    }
  } else if (typeof num === "number") {
    val = num;
  } else {
    throw new TypeError(`num 必须是数字或字符串，当前: ${typeof num}`);
  }

  if (![1, 2, 4].includes(byteLen)) {
    throw new Error(`不支持的字节长度: ${byteLen}（支持 1、2、4）`);
  }

  /* Handle float */
  if (float) {
    if (byteLen !== 4) {
      throw new Error(`浮点数仅支持 4 字节，当前: ${byteLen}`);
    }
    const buffer = new ArrayBuffer(4);
    const view = new DataView(buffer);
    view.setFloat32(0, val, le);
    return new Uint8Array(buffer);
  }

  /* Handle integer */
  let minValue, maxValue;
  if (signed) {
    /* Signed: -2^(n-1) ~ 2^(n-1) - 1 */
    minValue = -Math.pow(2, byteLen * 8 - 1);
    maxValue = Math.pow(2, byteLen * 8 - 1) - 1;
  } else {
    /* Unsigned: 0 ~ 2^n - 1 */
    minValue = 0;
    maxValue = Math.pow(2, byteLen * 8) - 1;
  }

  if (!Number.isInteger(val)) {
    throw new Error(`整数模式下值必须是整数，当前: ${val}`);
  }

  if (val < minValue || val > maxValue) {
    throw new Error(
      `值 ${val} 超出 ${byteLen} 字节${signed ? "有符号" : "无符号"}范围 ` +
        `(${minValue} ~ ${maxValue} / 0x${maxValue.toString(16).toUpperCase()})`,
    );
  }

  const buffer = new ArrayBuffer(byteLen);
  const view = new DataView(buffer);

  if (signed) {
    if (byteLen === 1) view.setInt8(0, val);
    else if (byteLen === 2) view.setInt16(0, val, le);
    else if (byteLen === 4) view.setInt32(0, val, le);
  } else {
    if (byteLen === 1) view.setUint8(0, val);
    else if (byteLen === 2) view.setUint16(0, val, le);
    else if (byteLen === 4) view.setUint32(0, val, le);
  }

  return new Uint8Array(buffer);
}

/**
 * Convert milliseconds to object {d, h, m, s, ms}
 * @param {number} ms - milliseconds
 * @returns {object} - {d, h, m, s, ms}
 */
function ms2dhms(ms) {
  const totalSeconds = Math.floor(ms / 1000);
  const msRemainder = ms % 1000;
  const d = Math.floor(totalSeconds / 86400);
  const h = Math.floor((totalSeconds % 86400) / 3600);
  const m = Math.floor((totalSeconds % 3600) / 60);
  const s = totalSeconds % 60;
  return { d, h, m, s, ms: msRemainder };
}

/**
 * Read file content as text string
 * @async
 * @param {File} file - File object to read
 * @param {string} [encoding='gbk'] - Encoding of the file content, defaults to 'gbk'
 * @returns {Promise<string>} File content as text string
 * @throws {Error}
 *   - Read file as text failed
 */
function readFileAsText(file, encoding = "gbk") {
  return new Promise((resolve, reject) => {
    const reader = new FileReader();
    reader.onload = (e) => {
      const text = new TextDecoder(encoding).decode(e.target.result);
      resolve(text);
    };
    reader.onerror = () => reject(new Error("Read file as text failed"));
    reader.readAsArrayBuffer(file);
  });
}

/**
 * Parse an Excel file into a list of ServiceDataObject
 * @async
 * @param {ArrayBuffer} data - Excel file data
 * @param {string} assignedSheet - Name of the sheet to parse
 * @param {boolean} isStrictMatch - Whether to strictly match the sheet name
 * @returns {Array<ServiceDataObject>} List of ServiceDataObject
 */
async function parseCanopenExcel(data, assignedSheet, isStrictMatch) {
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

  // Generate a list of ServiceDataObject from the data rows
  const doList = [];
  dataRows.forEach((row, idx) => {
    const dataTypeName = String(row["数据类型"] ?? "")
      .replace(/\s/g, "")
      .toUpperCase();

    // If the data type is empty, only fill in the name, leave the others empty
    if (!dataTypeName) {
      doList.push(
        new ServiceDataObject({
          name: String(row["功能名称"]).trim(),
          value: "",
          unit: "",
        }),
      );
      return;
    }

    /* Create data type by CanopenDataType.create */
    let dataTypeObj;
    try {
      dataTypeObj = CanopenDataType.create(dataTypeName);
    } catch (e) {
      console.warn(`'${String(row["功能名称"]).trim()}' 含无效的数据类型 '${dataTypeName}, 跳过该行`);
      return;
    }

    /* Handle data bit */
    let dataBit = toUpperStr(row["数据位（bit）"] ?? "")
      .replace(/\s/g, "")
      .replace("BIT", "");
    if (isNumber(dataBit)) {
      dataBit = parseInt(dataBit, 10);
    }

    /* Handle factor */
    let factor = String(row["分辨率"] ?? "").replace(/\s/g, "");
    if (isNumber(factor)) {
      factor = parseFloat(factor);
      if (factor === 0) {
        factor = 1;
        console.warn(`'${String(row["功能名称"]).trim()}' 含无效的分辨率 '${factor}, 已自动改为 1`);
      }
    }

    /* Handle offset */
    let offset = String(row["偏移量"] ?? "").replace(/\s/g, "");
    if (isNumber(offset)) {
      offset = parseFloat(offset);
    }

    doList.push(
      new ServiceDataObject({
        id: idx,
        name: String(row["功能名称"]).trim(),
        index: formatHexStr(row["索引HEX"], 2),
        subindex: formatHexStr(row["子索引HEX"], 1),
        dataType: dataTypeObj,
        dataPosition: toUpperStr(row["数据位置"].replace(/\s/g, "")),
        dataBit: dataBit,
        factor: factor,
        offset: offset,
        dataRange: String(row["数据范围"] ?? "").replace(/\s/g, ""),
        permission: toUpperStr(row["操作权限"]).replace(/\s/g, "").split("/"),
        unit: String(row["单位"] ?? "").replace(/\s/g, ""),
        note: String(row["备注"] ?? "").trim(),
        value: null,
        data: null,
      }),
    );
  });

  return doList;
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
 * DBC Playground - DBC file parser (Vector CANdb++ format).
 * Lenient, line-based parser with error/ignored-line tracking.
 * Supports: VERSION, NS_, BS_, BU_, BO_, SG_ (incl. multiplexing),
 * CM_, VAL_, VAL_TABLE_, BA_DEF_, BA_DEF_DEF_, BA_, SIG_VALTYPE_.
 */
class DbcParser {
  constructor() {
    this._baDefs = {};
    this._baDefaults = {};
    this.data = {};
  }

  static RE_SG =
    /^\s*SG_\s+(\S+)\s*(M|m\d+)?\s*:\s*(-?\d+)\|(\d+)@([01])([+-])\s*\(\s*([^,]+?)\s*,\s*([^)]+?)\s*\)\s*\[\s*([^|]+?)\s*\|\s*([^\]]+?)\s*\]\s*"((?:[^"\\]|\\.)*)"\s*(.*)$/;
  static RE_BO = /^BO_\s+(\d+)\s+(\S+)\s*:\s*(\d+)\s*(\S*)\s*$/;
  static RE_CM_BO = /^CM_\s+BO_\s+(\d+)\s+"((?:[^"\\]|\\.)*)"\s*;?\s*$/;
  static RE_CM_SG = /^CM_\s+SG_\s+(\d+)\s+(\S+)\s+"((?:[^"\\]|\\.)*)"\s*;?\s*$/;
  static RE_CM_BU = /^CM_\s+BU_\s+(\S+)\s+"((?:[^"\\]|\\.)*)"\s*;?\s*$/;
  static RE_VAL = /^VAL_\s+(\d+)\s+(\S+)\s+(.*?)\s*;\s*$/;
  static RE_VT = /^VAL_TABLE_\s+(\S+)\s+(.*?)\s*;\s*$/;
  static RE_BADef = /^BA_DEF_\s*(BO_|SG_|BU_|EV_)?\s*"([^"]+)"\s+(.*?)\s*;\s*$/;
  static RE_BADefDef = /^BA_DEF_DEF_\s+"([^"]+)"\s+(.*?)\s*;\s*$/;
  static RE_BA = /^BA_\s+"([^"]+)"\s+(BO_|SG_|BU_|EV_)\s+(.*?)\s*;\s*$/;
  /* Fixed by ZYD.
          (\S+)\s+(\d+) → (\S+)\s*:?\s+(\d+)
          That is, an optional ':' is allowed between the signal name and the type number. */
  // static RE_SIGVALTYPE = /^SIG_VALTYPE_\s+(\d+)\s+(\S+)\s+(\d+)\s*;?\s*$/;
  static RE_SIGVALTYPE = /^SIG_VALTYPE_\s+(\d+)\s+(\S+)\s*:?\s+(\d+)\s*;?\s*$/;
  static RE_NUM = /^-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?$/;

  static num(s, fallback) {
    if (s == null) return fallback;
    s = String(s).trim();
    if (!DbcParser.RE_NUM.test(s)) return fallback;
    var v = parseFloat(s);
    return isNaN(v) ? fallback : v;
  }

  static unquote(s) {
    return String(s == null ? "" : s)
      .replace(/\\"/g, '"')
      .replace(/\\\\/g, "\\");
  }

  /**
   * parse(text) -> { version, nodes, messages, errors, ignored, valueTables }
   * message: { rawId, id, ext, name, dlc, sender, comment, cycleTime, attrs, signals }
   * signal:  { name, startBit, length, order('intel'|'motorola'), signed, isFloat,
   *            scale, offset, min, max, unit, receivers, comment, mux(null|'M'|n),
   *            valueTable, startValue, attrs }
   */
  load(text) {
    this._baDefs = {};
    this._baDefaults = {};
    this.data = {};

    var out = {
      source: text,
      version: "",
      nodes: [],
      nodeComments: {},
      messages: [],
      valueTables: {},
      errors: [], // {line, text, reason}
      ignored: 0,
    };
    if (!text || !text.trim()) {
      out.errors.push({ line: 0, text: "", reason: "File is empty" });
      return out;
    }
    var lines = String(text).replace(/\r\n?/g, "\n").split("\n");
    var byRawId = {};
    var current = null;
    var inNs = false;

    for (var i = 0; i < lines.length; i++) {
      var line = lines[i];
      var ln = i + 1;
      var t = line.trim();

      if (inNs) {
        if (t === "") inNs = false;
        continue;
      }
      if (t === "" || t === "BS_:") continue;

      try {
        if (/^NS_\s*:?/.test(t)) {
          inNs = true;
          continue;
        }

        if (t.indexOf("VERSION") === 0) {
          var m = t.match(/^VERSION\s+"((?:[^"\\]|\\.)*)"/);
          out.version = m ? DbcParser.unquote(m[1]) : "";
          continue;
        }

        if (t.indexOf("BU_") === 0) {
          var m = t.match(/^BU_\s*:?\s*(.*)$/);
          if (m && m[1].trim()) {
            out.nodes = m[1].trim().split(/\s+/).filter(Boolean);
          }
          continue;
        }

        var m = t.match(DbcParser.RE_BO);
        if (m) {
          var rawId = parseInt(m[1], 10);
          var ext = rawId >= 0x80000000;
          var id = ext ? rawId - 0x80000000 : rawId;
          current = {
            rawId: rawId,
            id: id,
            ext: ext,
            name: m[2],
            dlc: parseInt(m[3], 10),
            sender: m[4] || "",
            comment: "",
            cycleTime: null,
            attrs: {},
            signals: [],
            line: ln,
          };
          out.messages.push(current);
          byRawId[rawId] = current;
          continue;
        }

        if (t.indexOf("SG_") === 0) {
          var m = t.match(DbcParser.RE_SG);
          if (!m) {
            out.errors.push({
              line: ln,
              text: t,
              reason: "Malformed SG_ line",
            });
            continue;
          }
          if (!current) {
            out.errors.push({
              line: ln,
              text: t,
              reason: "SG_ before any BO_",
            });
            continue;
          }
          var mux = null;
          if (m[2] === "M") mux = "M";
          else if (m[2] && m[2][0] === "m") mux = parseInt(m[2].slice(1), 10);
          var sig = {
            name: m[1],
            startBit: parseInt(m[3], 10),
            length: parseInt(m[4], 10),
            order: m[5] === "1" ? "intel" : "motorola",
            signed: m[6] === "-",
            isFloat: 0,
            scale: DbcParser.num(m[7], 1),
            offset: DbcParser.num(m[8], 0),
            min: DbcParser.num(m[9], null),
            max: DbcParser.num(m[10], null),
            unit: DbcParser.unquote(m[11]),
            receivers: (m[12] || "")
              .split(",")
              .map(function (s) {
                return s.trim();
              })
              .filter(Boolean),
            comment: "",
            mux: mux,
            valueTable: null,
            startValue: null,
            attrs: {},
            line: ln,
          };
          current.signals.push(sig);
          continue;
        }

        if (t.indexOf("CM_") === 0) {
          var m = t.match(DbcParser.RE_CM_SG);
          if (m) {
            var msg = byRawId[parseInt(m[1], 10)];
            var sg = msg && this._findSig(msg, m[2]);
            if (sg) sg.comment = DbcParser.unquote(m[3]);
            else out.ignored++;
            continue;
          }
          var m = t.match(DbcParser.RE_CM_BO);
          if (m) {
            var msg = byRawId[parseInt(m[1], 10)];
            if (msg) msg.comment = DbcParser.unquote(m[2]);
            else out.ignored++;
            continue;
          }
          var m = t.match(DbcParser.RE_CM_BU);
          if (m) {
            out.nodeComments[m[1]] = DbcParser.unquote(m[2]);
            continue;
          }
          out.ignored++;
          continue;
        }

        if (t.indexOf("VAL_") === 0) {
          var m = t.match(DbcParser.RE_VAL);
          if (m) {
            var msg = byRawId[parseInt(m[1], 10)];
            var sg = msg && this._findSig(msg, m[2]);
            if (sg) {
              sg.valueTable = sg.valueTable || {};
              var re = /(-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)\s+"((?:[^"\\]|\\.)*)"/g;
              var mm;
              while ((mm = re.exec(m[3])) !== null) sg.valueTable[mm[1]] = DbcParser.unquote(mm[2]);
            } else out.ignored++;
            continue;
          }
          out.ignored++;
          continue;
        }

        if (t.indexOf("VAL_TABLE_") === 0) {
          var m = t.match(DbcParser.RE_VT);
          if (m) {
            var tbl = {};
            var re = /(-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)\s+"((?:[^"\\]|\\.)*)"/g;
            var mm;
            while ((mm = re.exec(m[2])) !== null) tbl[mm[1]] = DbcParser.unquote(mm[2]);
            out.valueTables[m[1]] = tbl;
          }
          continue;
        }

        if (t.indexOf("BA_DEF_DEF_") === 0) {
          var m = t.match(DbcParser.RE_BADefDef);
          if (m) {
            this._baDefaults = this._baDefaults || {};
            this._baDefaults[m[1]] = DbcParser.num(m[2], m[2]);
          }
          continue;
        }

        if (t.indexOf("BA_DEF_") === 0) {
          var m = t.match(DbcParser.RE_BADef);
          if (m) {
            var scope = m[1] || "";
            var kind = m[3].split(/\s+/)[0].toUpperCase();
            var def = {
              scope: scope.replace(/_$/, ""),
              kind: kind,
              name: m[2],
              raw: m[3],
            };
            if (kind === "ENUM") {
              def.enums = [];
              var re = /"((?:[^"\\]|\\.)*)"/g,
                mm;
              while ((mm = re.exec(m[3])) !== null) def.enums.push(DbcParser.unquote(mm[1]));
            }
            this._baDefs = this._baDefs || {};
            this._baDefs[m[2]] = def;
          }
          continue;
        }

        if (t.indexOf("BA_") === 0) {
          var m = t.match(DbcParser.RE_BA);
          if (m) {
            var attrName = m[1],
              scope = m[2],
              rest = m[3].trim();
            var valTok = rest.split(/\s+/).pop();
            var val = DbcParser.num(valTok, null);
            if (val === null) val = valTok; // string/enum value kept as-is
            if (scope === "BO_") {
              var idTok = rest.split(/\s+/)[0];
              var msg = byRawId[parseInt(idTok, 10)];
              if (msg) {
                msg.attrs[attrName] = val;
                if (attrName === "GenMsgCycleTime" && typeof val === "number") msg.cycleTime = val;
              } else out.ignored++;
            } else if (scope === "SG_") {
              var parts = rest.split(/\s+/);
              if (parts.length >= 3) {
                var msg = byRawId[parseInt(parts[0], 10)];
                var sg = msg && this._findSig(msg, parts[1]);
                if (sg) {
                  sg.attrs[attrName] = val;
                  if (attrName === "GenSigStartValue" && typeof val === "number") sg.startValue = val;
                } else out.ignored++;
              } else out.ignored++;
            } else if (scope === "BU_") {
              /* node attribute - parsed, not displayed */
            } else out.ignored++;
            continue;
          }
          out.ignored++;
          continue;
        }

        if (t.indexOf("SIG_VALTYPE_") === 0) {
          var m = t.match(DbcParser.RE_SIGVALTYPE);
          if (m) {
            var msg = byRawId[parseInt(m[1], 10)];
            var sg = msg && this._findSig(msg, m[2]);
            if (sg) {
              var vt = parseInt(m[3], 10);
              if (vt === 1 || vt === 2) sg.isFloat = vt; // 1=float32, 2=float64
            }
          }
          continue;
        }

        /* Recognized-but-ignored sections */
        if (
          /^(EV_|ENVVAR|SGTYPE_|SGTYPE|BA_DEF_REL_|BA_REL_|SIG_GROUP_|CAT_|CAT_DEF_|FILTER|EV_DATA|VECTVAR|SystemSignal|System)/.test(
            t,
          )
        ) {
          out.ignored++;
          continue;
        }

        out.ignored++;
      } catch (e) {
        out.errors.push({
          line: ln,
          text: t,
          reason: "Parser exception: " + (e && e.message),
        });
      }
    }

    /* Post-process: multiplexor index + computed helpers */
    for (var mi = 0; mi < out.messages.length; mi++) {
      var msg = out.messages[mi];
      var muxSig = null;
      var muxValues = {};
      for (var si = 0; si < msg.signals.length; si++) {
        if (msg.signals[si].mux === "M") {
          muxSig = msg.signals[si];
          break;
        }
      }
      msg.muxSignal = muxSig;
      if (muxSig) {
        for (var si = 0; si < msg.signals.length; si++) {
          var s2 = msg.signals[si];
          if (typeof s2.mux === "number") muxValues[s2.mux] = true;
        }
        msg.muxGroups = Object.keys(muxValues)
          .map(Number)
          .sort(function (a, b) {
            return a - b;
          });
      } else {
        msg.muxGroups = [];
      }
    }

    this.data = out;
    return out;
  }

  _findSig(msg, name) {
    for (var i = 0; i < msg.signals.length; i++) {
      if (msg.signals[i].name === name) return msg.signals[i];
    }
    return null;
  }

  getMsgByRawId(rawId) {
    const messages = this.data?.messages;
    if (messages) {
      for (var i = 0; i < messages.length; i++) {
        if (messages[i].rawId === rawId) return messages[i];
      }
    }
    return null;
  }
}

/**
 * DBC Playground - signal pack/unpack engine.
 *  Implements the exact DBC bit-numbering semantics:
 *  - Intel (little endian): startBit = position of the LSB
 *    (message bit number = byte*8 + bit-in-byte, LSB of byte 0 = 0)
 *  - Motorola (big endian): startBit = position of the MSB in
 *    "sawtooth" numbering (identical byte/bit mapping)
 *  Supports IEEE-754 float32/float64 signals (SIG_VALTYPE_).
 * @note values may exceed 32 bits -> powers of two are computed with Math.pow, never with shifts (32-bit trap).
 */
class DbcSignalEngine {
  constructor() {
    this.POW2 = [];
    for (let i = 0; i <= 64; i++) this.POW2.push(Math.pow(2, i));
  }

  bitNumbers(sig) {
    var L = sig.length,
      res = [];
    if (sig.order === "intel") {
      for (var j = 0; j < L; j++) res.push(sig.startBit + j);
      return res;
    }
    var fromMsb = [sig.startBit],
      cur = sig.startBit;
    for (var k = 1; k < L; k++) {
      cur = cur % 8 === 0 ? cur + 15 : cur - 1;
      fromMsb.push(cur);
    }
    for (var j2 = L - 1; j2 >= 0; j2--) res.push(fromMsb[j2]);
    return res;
  }

  byteSpan(positions) {
    var lo = Infinity,
      hi = -1;
    for (var i = 0; i < positions.length; i++) {
      var b = positions[i] >> 3;
      if (b < lo) lo = b;
      if (b > hi) hi = b;
    }
    return { lo: lo, hi: hi };
  }

  isByteAlignedFloat(sig) {
    if (sig.isFloat === 1 && sig.length !== 32) return false;
    if (sig.isFloat === 2 && sig.length !== 64) return false;
    if (!sig.isFloat) return false;
    var pos = this.bitNumbers(sig);
    if (pos.length === 0) return false;
    var lo = Math.min.apply(null, pos),
      hi = Math.max.apply(null, pos);
    return lo % 8 === 0 && hi - lo + 1 === pos.length;
  }

  /* raw -> physical */
  rawToPhysical(raw, sig) {
    return raw * sig.scale + sig.offset;
  }

  /* physical -> raw (rounded, unclamped) */
  physicalToRaw(phys, sig) {
    var r = (phys - sig.offset) / sig.scale;
    return Math.round(r * 1e6) / 1e6;
  }

  /* clamp raw into the representable range (signed-aware) */
  clampRaw(raw, sig) {
    var lo, hi;
    if (sig.signed) {
      lo = -this.POW2[sig.length - 1];
      hi = this.POW2[sig.length - 1] - 1;
    } else {
      lo = 0;
      hi = this.POW2[sig.length] - 1;
    }
    raw = Math.round(raw);
    if (raw < lo) return lo;
    if (raw > hi) return hi;
    return raw;
  }

  /* Extract raw value of a signal from data bytes */
  unpack(data, sig, pos) {
    pos = pos || this.bitNumbers(sig);
    if (this.isByteAlignedFloat(sig)) {
      return this.unpackFloat(data, sig, pos);
    }
    var raw = 0;
    for (var j = 0; j < pos.length; j++) {
      var n = pos[j];
      var b = data[n >> 3];
      if (b == null) return null;
      var bit = (b >> (n & 7)) & 1;
      if (bit) raw += this.POW2[j];
    }
    if (sig.signed && raw >= this.POW2[sig.length - 1]) raw -= this.POW2[sig.length];
    return raw;
  }

  unpackFloat(data, sig, pos) {
    var nBytes = sig.length / 8;
    var msbFirst = [];
    for (var k = pos.length - 1; k >= 0; k -= 8) {
      /* find byte number of bit k..k-7 */
      var byteIdx = pos[k] >> 3;
      msbFirst.push(data[byteIdx] || 0);
    }
    /* msbFirst now holds whole bytes, MSB byte first (contiguity verified) */
    var littleEndian = sig.order === "intel";
    /* For Intel the bytes in memory are LSB-byte first; msbFirst[0] is the
               MSB byte -> memory order is reversed */
    var mem = littleEndian ? msbFirst.slice().reverse() : msbFirst;
    var buf = new ArrayBuffer(8);
    var dv = new DataView(buf);
    for (var i = 0; i < mem.length; i++) dv.setUint8(i, mem[i]);
    return sig.isFloat === 1 ? dv.getFloat32(0, littleEndian) : dv.getFloat64(0, littleEndian);
  }

  /* Write raw value of a signal into a byte array (mutates data) */
  pack(data, raw, sig, pos) {
    pos = pos || this.bitNumbers(sig);
    if (this.isByteAlignedFloat(sig)) {
      this.packFloat(data, raw, sig, pos);
      return;
    }
    raw = this.clampRaw(raw, sig);
    for (var j = 0; j < pos.length; j++) {
      var n = pos[j];
      var bit = (raw >> j) & 1; /* j <= 63; use division for j >= 32 */
      if (j >= 32) bit = Math.floor(raw / this.POW2[j]) % 2;
      var bi = n >> 3;
      data[bi] = (data[bi] || 0) & ~(1 << (n & 7));
      if (bit) data[bi] = (data[bi] || 0) | (1 << (n & 7));
    }
  }

  packFloat(data, value, sig, pos) {
    var buf = new ArrayBuffer(8);
    var dv = new DataView(buf);
    var littleEndian = sig.order === "intel";
    if (sig.isFloat === 1) dv.setFloat32(0, value, littleEndian);
    else dv.setFloat64(0, value, littleEndian);
    var nBytes = sig.length / 8;
    var mem = [];
    for (var i = 0; i < nBytes; i++) mem.push(dv.getUint8(i));
    var msbFirst = littleEndian ? mem.slice().reverse() : mem;
    var k = pos.length - 1,
      bi = 0;
    while (k >= 0 && bi < msbFirst.length) {
      var byteIdx = pos[k] >> 3;
      data[byteIdx] = msbFirst[bi];
      k -= 8;
      bi++;
    }
  }

  /* Which muxed signals are active for a given decoded mux raw value */
  muxActive(sig, muxRaw) {
    if (sig.mux == null || sig.mux === "M") return true;
    return sig.mux === muxRaw;
  }

  /* Decode a full message -> array of rows:
         { sig, raw, phys, label, active, byteSpan, positions } */
  decodeMessage(msg, data) {
    var rows = [];
    var muxRaw = null;
    if (msg.muxSignal) {
      muxRaw = this.unpack(data, msg.muxSignal);
    }
    for (var i = 0; i < msg.signals.length; i++) {
      var sig = msg.signals[i];
      var pos = this.bitNumbers(sig);
      var raw = this.unpack(data, sig, pos);
      var phys = raw == null ? null : this.rawToPhysical(raw, sig);
      var label = null;
      /* Changed by ZYD
                     The value table used is set according to physical values, which is a non-standard approach. */
      // } else if (raw != null && sig.valueTable && sig.valueTable[String(Math.round(raw))] != null) {
      //     label = sig.valueTable[String(Math.round(raw))];
      // }
      // if (raw != null && sig.valueTable && sig.valueTable[String(raw)] != null) {
      //     label = sig.valueTable[String(raw)];
      // } else if (raw != null && sig.valueTable && sig.valueTable[String(Math.round(raw))] != null) {
      //     label = sig.valueTable[String(Math.round(raw))];
      // }
      if (phys != null && sig.valueTable && sig.valueTable[String(phys)] != null) {
        label = sig.valueTable[String(phys)];
      } else if (phys != null && sig.valueTable && sig.valueTable[String(Math.round(phys))] != null) {
        label = sig.valueTable[String(Math.round(phys))];
      }
      rows.push({
        sig: sig,
        raw: raw,
        phys: phys,
        label: label,
        active: this.muxActive(sig, muxRaw),
        positions: pos,
        byteSpan: this.byteSpan(pos),
      });
    }
    return rows;
  }

  /* Encode a message from physical values.
          values: { signalName: physicalValue }
          opts.muxValue: raw value forced for the multiplexor (optional)
          -> { data: byteArray, conflicts: [names], muxRaw } */
  encodeMessage(msg, values, opts) {
    const _addConflict = (a, b) => {
      var key = a + " / " + b;
      var keyR = b + " / " + a;
      if (conflicts.indexOf(key) < 0 && conflicts.indexOf(keyR) < 0) conflicts.push(key);
    };

    const _writeSignal = (sig, physVal) => {
      var pos = this.bitNumbers(sig);
      if (sig.isFloat) {
        this.packFloat(data, physVal, sig, pos);
        for (var p = 0; p < pos.length; p++) {
          if (written[pos[p]] != null && written[pos[p]] !== sig.name) _addConflict(sig.name, written[pos[p]]);
          else written[pos[p]] = sig.name;
        }
        return;
      }
      var raw = this.clampRaw(this.physicalToRaw(physVal, sig), sig);
      if (sig.signed && raw < 0) raw += this.POW2[sig.length]; /* to unsigned bit pattern */
      for (var j = 0; j < pos.length; j++) {
        var bit = j >= 32 ? Math.floor(raw / this.POW2[j]) % 2 : (raw >> j) & 1;
        var n = pos[j];
        var bi = n >> 3;
        if (written[n] != null && written[n] !== sig.name) _addConflict(sig.name, written[n]);
        else written[n] = sig.name;
        data[bi] = data[bi] & ~(1 << (n & 7)); /* clear bit (last writer wins) */
        if (bit) data[bi] = data[bi] | (1 << (n & 7)); /* set bit */
      }
    };

    opts = opts || {};
    var data = [];
    for (var i = 0; i < Math.max(msg.dlc, 8); i++) data.push(0);
    var written = {}; /* bitNo -> "sigName" */
    var conflicts = [];
    var muxRaw = null;

    if (msg.muxSignal) {
      var mv =
        opts.muxValue != null
          ? opts.muxValue
          : values[msg.muxSignal.name] != null
            ? this.physicalToRaw(values[msg.muxSignal.name], msg.muxSignal)
            : 0;
      muxRaw = Math.round(this.clampRaw(mv, msg.muxSignal));
      _writeSignal(msg.muxSignal, this.rawToPhysical(muxRaw, msg.muxSignal));
      values = Object.assign({}, values);
      delete values[msg.muxSignal.name];
    }

    for (var i2 = 0; i2 < msg.signals.length; i2++) {
      var sig = msg.signals[i2];
      if (sig.mux === "M") continue;
      if (typeof sig.mux === "number" && muxRaw != null && sig.mux !== muxRaw) continue;
      if (values[sig.name] == null) continue;
      _writeSignal(sig, values[sig.name]);
    }

    data.length = Math.max(msg.dlc, 8);
    return { data: data, conflicts: conflicts, muxRaw: muxRaw };
  }

  /* J1939 29-bit ID decomposition -> null when not applicable */
  j1939(id, ext) {
    if (!ext || id < 0 || id > 0x1fffffff) return null;
    var prio = (id >>> 26) & 0x7;
    var pf = (id >>> 16) & 0xff;
    var ps = (id >>> 8) & 0xff;
    var sa = id & 0xff;
    var pgn = pf >= 240 ? (id >>> 8) & 0x3ffff : (id >>> 8) & 0x3ff00;
    return {
      priority: prio,
      pgn: pgn,
      pf: pf,
      ps: ps,
      sa: sa,
      pdu: pf >= 240 ? "PDU2 (broadcast)" : "PDU1 (peer-to-peer)",
    };
  }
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
      nodeId: document.getElementById("nodeId"),

      browserDiagSdoFileBtn: document.getElementById("browserDiagSdoFileBtn"),
      browserLocalSdoFileBtn: document.getElementById("browserLocalSdoFileBtn"),
      confirmedSdoFileName: document.getElementById("confirmedSdoFileName"),

      fileBrowserOverlay: document.getElementById("fileBrowserOverlay"),
      fileBrowserRootBtn: document.getElementById("fileBrowserRootBtn"),
      fileBrowserCloseBtn: document.getElementById("fileBrowserCloseBtn"),
      fileBrowserTitle: document.getElementById("fileBrowserTitle"),
      fileBrowserPath: document.getElementById("fileBrowserPath"),
      fileBrowserList: document.getElementById("fileBrowserList"),
      fileBrowserConfirmBtn: document.getElementById("fileBrowserConfirmBtn"),
      fileBrowserCancelBtn: document.getElementById("fileBrowserCancelBtn"),

      sdoDataSection: document.getElementById("sdoDataSection"),
      sdoSearchInput: document.getElementById("sdoSearchInput"),
      sdoTableBody: document.getElementById("sdoTableBody"),
      sdoRefreshAllBtn: document.getElementById("sdoRefreshAllBtn"),

      sdoEditOverlay: document.getElementById("sdoEditOverlay"),
      sdoEditRefreshBtn: document.getElementById("sdoEditRefreshBtn"),
      sdoEditCloseBtn: document.getElementById("sdoEditCloseBtn"),
      sdoEditCancelBtn: document.getElementById("sdoEditCancelBtn"),
      sdoEditConfirmBtn: document.getElementById("sdoEditConfirmBtn"),
      sdoEditQuickWriteBtn: document.getElementById("sdoEditQuickWriteBtn"),
      sdoEditId: document.getElementById("sdoEditId"),
      sdoEditName: document.getElementById("sdoEditName"),
      sdoEditIndex: document.getElementById("sdoEditIndex"),
      sdoEditDataType: document.getElementById("sdoEditDataType"),
      sdoEditDataPosition: document.getElementById("sdoEditDataPosition"),
      sdoEditDataBit: document.getElementById("sdoEditDataBit"),
      sdoEditFactor: document.getElementById("sdoEditFactor"),
      sdoEditOffset: document.getElementById("sdoEditOffset"),
      sdoEditDataRange: document.getElementById("sdoEditDataRange"),
      sdoEditPermission: document.getElementById("sdoEditPermission"),
      sdoEditUnit: document.getElementById("sdoEditUnit"),
      sdoEditNote: document.getElementById("sdoEditNote"),
      sdoEditValue: document.getElementById("sdoEditValue"),
      sdoEditData: document.getElementById("sdoEditData"),
      sdoEditInputContainer: document.getElementById("sdoEditInputContainer"),
      sdoEditError: document.getElementById("sdoEditError"),

      sdoGroupOverlay: document.getElementById("sdoGroupOverlay"),
      sdoGroupCloseBtn: document.getElementById("sdoGroupCloseBtn"),
      sdoGroupExpandAllBtn: document.getElementById("sdoGroupExpandAllBtn"),
      sdoGroupCollapseAllBtn: document.getElementById("sdoGroupCollapseAllBtn"),

      sideButton: document.getElementById("sideButton"),
      sidePanel: document.getElementById("sidePanel"),
      sidePanelMenuBtn: document.getElementById("sidePanelMenuBtn"),
      sidePanelCloseBtn: document.getElementById("sidePanelCloseBtn"),
      sidePanelTbody: document.getElementById("sidePanelTbody"),
      sidePanelStartBtn: document.getElementById("sidePanelStartBtn"),
      sidePanelStopBtn: document.getElementById("sidePanelStopBtn"),

      dbcMenuOverlay: document.getElementById("dbcMenuOverlay"),
      dbcMenuCloseBtn: document.getElementById("dbcMenuCloseBtn"),
      browserLocalDbcFileBtn: document.getElementById("browserLocalDbcFileBtn"),
      browserDiagDbcFileBtn: document.getElementById("browserDiagDbcFileBtn"),
      dbcFileList: document.getElementById("dbcFileList"),

      sideGroupOverlay: document.getElementById("sideGroupOverlay"),
      sideGroupCloseBtn: document.getElementById("sideGroupCloseBtn"),
      sideGroupExpandAllBtn: document.getElementById("sideGroupExpandAllBtn"),
      sideGroupCollapseAllBtn: document.getElementById("sideGroupCollapseAllBtn"),

      signalDetailOverlay: document.getElementById("signalDetailOverlay"),
      signalDetailCloseBtn: document.getElementById("signalDetailCloseBtn"),
      signalDetailDbcName: document.getElementById("signalDetailDbcName"),
      signalDetailMsgName: document.getElementById("signalDetailMsgName"),
      signalDetailMsgDesc: document.getElementById("signalDetailMsgDesc"),
      signalDetailMsgIdDlc: document.getElementById("signalDetailMsgIdDlc"),
      signalDetailMsgCycleType: document.getElementById("signalDetailMsgCycleType"),
      signalDetailSigName: document.getElementById("signalDetailSigName"),
      signalDetailSigDesc: document.getElementById("signalDetailSigDesc"),
      signalDetailSigStartBit: document.getElementById("signalDetailSigStartBit"),
      signalDetailSigLength: document.getElementById("signalDetailSigLength"),
      signalDetailSigByteOrder: document.getElementById("signalDetailSigByteOrder"),
      signalDetailSigDataType: document.getElementById("signalDetailSigDataType"),
      signalDetailSigScale: document.getElementById("signalDetailSigScale"),
      signalDetailSigOffset: document.getElementById("signalDetailSigOffset"),
      signalDetailSigRange: document.getElementById("signalDetailSigRange"),
      signalDetailSigUnit: document.getElementById("signalDetailSigUnit"),
      signalDetailSigValueTable: document.getElementById("signalDetailSigValueTable"),
      signalDetailSigMux: document.getElementById("signalDetailSigMux"),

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
    this.isSdoClientStarted = false; // Whether the SDO client is started
    this.isSdoLoading = false; // Whether the SDO data is loading

    this.browserAllowedFileType = BrowserFileType.NONE; //  Allowed selecting file type
    this.browserCurrentPath = "/"; // Current browser path
    this.browserFiles = []; // File object list for current browser path from server
    this.browserSelectedFile = null; // Selected file in browser
    this.browserConfirmedSdoFile = null; // Confirmed SDO file in browser
    this.browserConfirmedDbcFile = null; // Confirmed DBC file in browser

    this.doList = []; // ServiceDataObject list: ServiceDataObject[]
    this.sdoGroupCollapseStates = new Map(); // SDO group collapse state: groupName -> bool (collapsed)
    this.pendingSdoRequests = new Map(); // Pending SDO requests: id -> { resolve, reject, timer }
    this.sdoRequestTimeout = 3000; // SDO request timeout, in milliseconds
    this.editingDoObj = null; // Editing ServiceDataObject
    this.editingSdoControl = null; // Editing SDO value input control
    this.editingSdoValidate = null; // Editing SDO value input validate function

    this.isSidePanelOpen = false; // Whether the side panel is open
    this.isSideButtonDragging = false; // Whether the side button is being dragged
    this.isSideButtonMoved = false; // Whether the side button has been moved
    this.sideButtonTop = null; // Side button top position
    this.sideButtonDragStartY = 0; // Side button drag start Y position
    this.sideButtonStartTop = 0; // Side button start top position

    this.dbcSignalEngine = new DbcSignalEngine(); // DBC signal engine, for decoding CAN frame
    this.dbcList = []; // Parsed DBC file list, [{ fileName, dbc}]
    this.dbcMsgOrderList = []; // Message order(key list), ensure group rendering order in the side panel
    this.dbcMsgRawIdMap = new Map(); // rawId -> { msg, key }, for quick search msg by can frame rawId
    this.sidePanelRowCache = new Map(); // key -> { groupTr, sizeTd, dataSpan, indicator,
    //          signalValueCells: Map<signalName, valueTd>,
    //          lastSize, lastFlashTime, lastDataHex,
    //          lastSignalValues: Map<signalName, value>,
    //        }
    this.sidePanelIndicatorFlashInterval = 300; // Side panel indicator flash interval, in milliseconds
    this.sidePanelGroupCollapseStates = new Map(); // key: `${fileName}:${msgId}` -> bool (collapsed)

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

    this.el.browserLocalSdoFileBtn.addEventListener("click", () => this._openLocalFileBrowser(BrowserFileType.SDO));
    this.el.browserDiagSdoFileBtn.addEventListener("click", () => this._openDiagFileBrowser(BrowserFileType.SDO));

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

    [this.el.nodeId].forEach((inp) => {
      inp.addEventListener("input", () => this._validateHexInput(inp));
    });

    /* SDO data operate */
    this.el.sdoSearchInput.addEventListener("keydown", (e) => {
      if (e.key === "Enter") {
        e.preventDefault();
        this._searchSdoByName(this.el.sdoSearchInput.value);
      }
    });
    let searchTimer = null;
    this.el.sdoSearchInput.addEventListener("input", () => {
      clearTimeout(searchTimer);
      searchTimer = setTimeout(() => {
        this._searchSdoByName(this.el.sdoSearchInput.value);
      }, 600);
    });
    this.el.sdoRefreshAllBtn.addEventListener("click", () => this._readAllSdo());

    /* SDO edit window */
    this.el.sdoEditCloseBtn.addEventListener("click", () => this._closeSdoEditWindow());
    this.el.sdoEditCancelBtn.addEventListener("click", () => this._closeSdoEditWindow());
    this.el.sdoEditConfirmBtn.addEventListener("click", () => this._confirmSdoEdit());
    this.el.sdoEditQuickWriteBtn.addEventListener("click", () => {
      this._quickWriteSdo();
    });
    this.el.sdoEditRefreshBtn.addEventListener("click", () => {
      if (this.editingDoObj) {
        this._openSdoEditWindow(this.editingDoObj, true);
      }
    });
    this.el.sdoEditOverlay.addEventListener("click", (e) => {
      if (e.target === this.el.sdoEditOverlay) {
        this._closeSdoEditWindow();
      }
    });

    /* SDO group manager window */
    this.el.sdoGroupCloseBtn.addEventListener("click", () => this._closeSdoGroupWindow());
    this.el.sdoGroupOverlay.addEventListener("click", (e) => {
      if (e.target === this.el.sdoGroupOverlay) {
        this._closeSdoGroupWindow();
      }
    });
    this.el.sdoGroupExpandAllBtn.addEventListener("click", () => {
      this._setAllSdoGroupsCollapsed(false);
      this._closeSdoGroupWindow();
    });
    this.el.sdoGroupCollapseAllBtn.addEventListener("click", () => {
      this._setAllSdoGroupsCollapsed(true);
      this._closeSdoGroupWindow();
    });

    /* Side button and side panel */
    this._bindSideButtonAndPanelEvents();

    /* DBC menu */
    this._bindDbcMenuEvents();

    /* DBC file browser */
    this.el.browserLocalDbcFileBtn.addEventListener("click", () => {
      this._openLocalFileBrowser(BrowserFileType.DBC);
    });
    this.el.browserDiagDbcFileBtn.addEventListener("click", () => this._openDiagFileBrowser(BrowserFileType.DBC));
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

    /* Bind the start/stop button event */
    if (this.el.sidePanelStartBtn) {
      this.el.sidePanelStartBtn.addEventListener("click", async () => {
        const ok = await this._startCanBrg();
        if (ok) {
          this.isCanBrgRunning = true;
          this._updateButtons();
        }
      });
    }
    if (this.el.sidePanelStopBtn) {
      this.el.sidePanelStopBtn.addEventListener("click", async () => {
        const ok = await this._stopCanBrg();
        if (ok) {
          this.isCanBrgRunning = false;
          this._updateButtons();
        }
      });
    }

    /* Side panel group manager window */
    this.el.sideGroupCloseBtn.addEventListener("click", () => this._closeSidePanelGroupWindow());
    this.el.sideGroupOverlay.addEventListener("click", (e) => {
      if (e.target === this.el.sideGroupOverlay) {
        this._closeSidePanelGroupWindow();
      }
    });
    this.el.sideGroupExpandAllBtn.addEventListener("click", () => {
      this._setAllSidePanelGroupsCollapsed(false);
      this._closeSidePanelGroupWindow();
    });
    this.el.sideGroupCollapseAllBtn.addEventListener("click", () => {
      this._setAllSidePanelGroupsCollapsed(true);
      this._closeSidePanelGroupWindow();
    });

    /* Signal detail window */
    this.el.signalDetailCloseBtn.addEventListener("click", () => this._closeSignalDetailWindow());
    this.el.signalDetailOverlay.addEventListener("click", (e) => {
      if (e.target === this.el.signalDetailOverlay) this._closeSignalDetailWindow();
    });
  }

  /**
   * Binds related events for the DBC menu popup window
   */
  _bindDbcMenuEvents() {
    /* Respond to open DBC menu window event  */
    const _openDbcMenu = () => {
      if (!this.el.dbcMenuOverlay) return;
      this._setBackgroundScroll(false);
      this.el.dbcMenuOverlay.classList.add("active");
    };

    /* Respond to close DBC menu window event  */
    const _closeDbcMenu = () => {
      if (!this.el.dbcMenuOverlay) return;
      this._setBackgroundScroll(true);
      this.el.dbcMenuOverlay.classList.remove("active");
    };

    this.el.sidePanelMenuBtn.addEventListener("click", (e) => {
      e.stopPropagation();
      _openDbcMenu();
    });

    this.el.dbcMenuCloseBtn.addEventListener("click", _closeDbcMenu);
    this.el.dbcMenuOverlay.addEventListener("click", (e) => {
      if (e.target === this.el.dbcMenuOverlay) _closeDbcMenu();
    });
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
            cmd: SdoClientReqCmd.STOP,
            baud: parseInt(this.el.baudrate.value.trim(), 10),
            nodeid: parseInt(this.el.nodeId.value.trim(), 16),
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
          console.error("发送停止 SDO Client 命令失败:", e);
        }

        try {
          const params = {
            id: 0,
            cmd: SdoClientReqCmd.STOP_CAN_BRG,
            baud: parseInt(this.el.baudrate.value.trim(), 10),
            nodeid: parseInt(this.el.nodeId.value.trim(), 16),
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
      return proto + this.host + "/WebSocket/sdo?token=" + _getToken();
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
    this.isSdoClientStarted = false;
    this.isCanBrgRunning = false;
    this._updateButtons();
    await this._stopSdo();
    await this._stopCanBrg();
    this._closeWebSocket();
    this.isManualDisconnect = true;
    this.browserConfirmedSdoFile = null;
    this._UpdateConfirmedSdoFileName(null);
    this.el.sdoSearchInput.value = "";
    this.el.sdoDataSection.style.display = "none";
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
   * @param {string|number} rawNodeId - Node ID (string like "0x7C" or decimal number), 0: ok, else: error
   */
  _recoveryParams(rawBaud, rawNodeId) {
    const baud = parseNumber(rawBaud);
    const nodeId = parseNumber(rawNodeId);

    const validBauds = [50, 100, 125, 250, 500, 800, 1000];
    if (baud !== null && validBauds.includes(baud)) {
      this.el.baudrate.value = baud;
    }

    if (nodeId !== null && nodeId >= 1 && nodeId <= 127) {
      this.el.nodeId.value = "0x" + nodeId.toString(16).toUpperCase();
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
          this._recoveryParams(jsonObj.baud, jsonObj.nodeid);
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

      this._updateSidePanelLiveData({ ff, rtr, dlc, id, data });
    }

    this._flashCanRxIndicator();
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
   * Handle selected SDO file from local file browser
   * @async
   * @param {File} file - The selected SDO file object
   */
  async _handleLocalSdoFile(file) {
    if (!file) return;

    this.browserConfirmedSdoFile = file.name;
    this._UpdateConfirmedSdoFileName(file.name);
    this._addMessage("已选择本设备文件: " + this.browserConfirmedSdoFile, "success");

    const data = await file.arrayBuffer();
    await this._parseSdoFile(data);
  }

  /**
   * Handle selected SDO file from diagnostic device file browser
   * @async
   * @param {string} filePath - The selected SDO file path
   */
  async _handleDiagSdoFile(filePath) {
    if (!filePath) return;

    const url = this.urlPrefix + "/filemanager" + filePath;
    const response = await fetch(url);

    if (!response.ok) {
      throw new Error(response.status + " " + response.statusText);
    }

    const data = await response.arrayBuffer();
    await this._parseSdoFile(data);
  }

  /**
   * Handle selected DBC files from local file browser
   * @async
   * @param {FileList} files - The selected files
   */
  async _handleLocalDbcFiles(files) {
    if (!files || files.length === 0) return;

    // Array<{file: string, dbc: Object}>
    const results = [];

    for (const file of files) {
      this._addMessage("已选择本设备文件: " + file.name, "success");

      if (this.dbcList.some((item) => item.fileName === file.name)) {
        this._addMessage(`已存在同名文件，跳过: ${file.name}`, "warning");
        alert(`已存在同名文件，跳过: ${file.name}`);
        continue;
      }

      try {
        const text = await readFileAsText(file);
        const dbc = new DbcParser();
        dbc.load(text);
        results.push({ fileName: file.name, dbc });
        this._addMessage(`解析成功: ${file.name}`, "success");
      } catch (err) {
        this._addMessage(`解析失败: ${file.name} - ${err.message}`, "error");
        alert(`解析失败: ${file.name}`);
      }
    }

    console.log(results);

    if (results.length > 0) {
      this.dbcList.push(...results);
      this._rebuildCanMsgIndex();
      this._renderDbcFileList();
      this._renderSidePanelTable(true);
    }
  }

  /**
   * Handle selected DBC file from diagnostic device file browser
   * @async
   * @param {string} filePath - The selected DBC file path
   */
  async _handleDiagDbcFile(filePath) {
    if (!filePath) return;

    const fileName = getBaseName(filePath);
    if (this.dbcList.some((item) => item.fileName === fileName)) {
      this._addMessage(`已存在同名文件，跳过: ${filePath}`, "warning");
      alert(`已存在同名文件，跳过: ${filePath}`);
      return;
    }

    const url = this.urlPrefix + "/filemanager" + filePath;
    const response = await fetch(url);

    if (!response.ok) {
      throw new Error(response.status + " " + response.statusText);
    }

    const data = await response.arrayBuffer();

    // Array<{file: string, dbc: Object}>
    const results = [];

    try {
      const text = new TextDecoder("gbk").decode(data);
      const dbc = new DbcParser();
      dbc.load(text);
      results.push({ fileName: fileName, dbc });
      this._addMessage(`解析成功: ${filePath}`, "success");
    } catch (err) {
      this._addMessage(`解析失败: ${filePath} - ${err.message}`, "error");
      alert(`解析失败: ${filePath}`);
    }

    console.log(results);

    if (results.length > 0) {
      this.dbcList.push(...results);
      this._rebuildCanMsgIndex();
      this._renderDbcFileList();
      this._renderSidePanelTable(true);
    }
  }

  /**
   * Parse SDO file, then render the SDO table.
   * @async
   * @param {ArrayBuffer} [data] - The SDO file data
   */
  async _parseSdoFile(data) {
    try {
      const doList = await parseCanopenExcel(data, "参数", false);
      if (!doList || doList.length === 0) {
        throw new Error("未找到有效的数据对象");
      }

      console.log(doList);

      this.doList = doList;
      this.sdoGroupCollapseStates.clear();
      this._renderSdoTable(true);
      this.el.sdoDataSection.style.display = "block";

      this._addMessage(`解析成功，共 ${doList.length} 条记录`, "success");

      this.isSdoClientStarted = true;
      this._updateButtons();
      let ok = await this._startSdo();
      if (ok) {
        await this._readAllSdo();
      } else {
        this.isSdoClientStarted = false;
        this._updateButtons();
      }
    } catch (err) {
      this._addMessage(err.message, "error");
      alert(err.message);
    }
  }

  /**
   * Open local file browser
   * @param {BrowserFileType} fileType - Allowed selecting file type, just SDO or DBC
   */
  _openLocalFileBrowser(fileType) {
    if (!BrowserFileType.isSdo(fileType) && !BrowserFileType.isDbc(fileType)) {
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

      if (BrowserFileType.isSdo(fileType)) {
        this._handleLocalSdoFile(files[0]);
      } else {
        this._handleLocalDbcFiles(files);
      }
    };
    input.click();
  }

  /**
   * Open diagnostic device file browser
   * @param {BrowserFileType} fileType - Allowed selecting file type, just SDO or DBC
   */
  _openDiagFileBrowser(fileType) {
    if (!BrowserFileType.isSdo(fileType) && !BrowserFileType.isDbc(fileType)) {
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
      this.browserConfirmedSdoFile = null;
      this._UpdateConfirmedSdoFileName(null);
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

    if (BrowserFileType.isSdo(this.browserAllowedFileType)) {
      this.browserConfirmedSdoFile = this.browserSelectedFile;
      this._UpdateConfirmedSdoFileName(this.browserSelectedFile);
      this._addMessage("已选择诊断仪文件: " + this.browserConfirmedSdoFile, "success");
      this._closeDiagFileBrowser(false);
      this._handleDiagSdoFile(this.browserConfirmedSdoFile);
    } else if (BrowserFileType.isDbc(this.browserAllowedFileType)) {
      this.browserConfirmedDbcFile = this.browserSelectedFile;
      this._addMessage("已选择诊断仪文件: " + this.browserConfirmedDbcFile, "success");
      this._closeDiagFileBrowser(false);
      this._handleDiagDbcFile(this.browserConfirmedDbcFile);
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
  //  SDO
  // ============================================================

  /**
   * Set single SDO group collapse state
   * @param {string} groupName - Group name
   * @param {boolean} collapsed - true to collapse, false to expand
   */
  _setSingleSdoGroupCollapsed(groupName, collapsed) {
    const tbody = this.el.sdoTableBody;
    if (!tbody) return;

    const groupTr = tbody.querySelector(`tr.sdo-group-row[data-group="${groupName}"]`);
    if (!groupTr) return;

    // Switch the arrow direction of the group row
    groupTr.classList.toggle("collapsed", collapsed);

    // From the group row down, until the next group row or the end, all belong to the group
    let sibling = groupTr.nextElementSibling;
    while (sibling && !sibling.classList.contains("sdo-group-row")) {
      if (sibling.classList.contains("sdo-item-row")) {
        sibling.classList.toggle("hidden", collapsed);
      }
      sibling = sibling.nextElementSibling;
    }
  }

  /**
   * Set all SDO group collapse states
   * @param {boolean} collapsed - true to collapse, false to expand
   */
  _setAllSdoGroupsCollapsed(collapsed) {
    const tbody = this.el.sdoTableBody;
    if (!tbody) return;

    tbody.querySelectorAll("tr.sdo-group-row").forEach((groupTr) => {
      const name = groupTr.dataset.group;
      this.sdoGroupCollapseStates.set(name, collapsed);
      groupTr.classList.toggle("collapsed", collapsed);
    });

    tbody.querySelectorAll("tr.sdo-item-row").forEach((tr) => {
      tr.classList.toggle("hidden", collapsed);
    });
  }

  /**
   * 搜索 SDO 名称，定位到第一个匹配项并高亮显示
   * @param {string} keyword - 搜索关键字
   * @returns {boolean} True if found, false otherwise
   */
  _searchSdoByName(keyword) {
    /**
     * Find the group name of a SDO entry
     * @param {ServiceDataObject} targetDoObj - Target SDO entry
     * @returns {string|null} Group name, or null if not found
     */
    const _findGroupNameOf = (targetDoObj) => {
      let currentGroupName = null;
      for (const doObj of this.doList) {
        const idEmpty = doObj.id === null || doObj.id === undefined || doObj.id === "";
        if (idEmpty) {
          currentGroupName = doObj.name || "(未命名)";
        } else if (doObj === targetDoObj) {
          return currentGroupName || "(未分组)";
        }
      }
      return null;
    };

    const kw = String(keyword ?? "")
      .trim()
      .toLowerCase();

    // Clear previous search highlight
    this.el.sdoTableBody
      .querySelectorAll("tr.sdo-item-row.search-hit")
      .forEach((tr) => tr.classList.remove("search-hit"));

    if (!kw) {
      return false;
    }

    if (!this.doList || this.doList.length === 0) {
      return false;
    }

    // Find the first entry whose name contains the keyword
    const target = this.doList.find(
      (doObj) => doObj.id != null && typeof doObj.name === "string" && doObj.name.toLowerCase().includes(kw),
    );

    if (!target) {
      return false;
    }

    // Ensure the group containing the target is expanded
    const groupName = _findGroupNameOf(target);
    if (groupName && this.sdoGroupCollapseStates.get(groupName) === true) {
      this.sdoGroupCollapseStates.set(groupName, false);
      this._setSingleSdoGroupCollapsed(groupName, false);
    }

    // Position the target entry in the center of the table
    const tr = this.el.sdoTableBody.querySelector(`tr.sdo-item-row[data-id="${target.id}"]`);
    if (!tr) {
      this._addMessage("搜索定位失败，请刷新表格", "error");
      return false;
    }

    tr.classList.add("search-hit");

    // Scroll to the target entry
    const container = this.el.sdoTableBody.closest(".sdo-table-container");
    if (container) {
      const containerRect = container.getBoundingClientRect();
      const trRect = tr.getBoundingClientRect();
      const offset = trRect.top - containerRect.top + container.scrollTop;
      const targetScroll = offset - (container.clientHeight - trRect.height) / 2;

      container.scrollTo({
        top: Math.max(0, targetScroll),
        behavior: "smooth",
      });
    } else {
      tr.scrollIntoView({ behavior: "smooth", block: "nearest" });
    }

    return true;
  }

  /**
   * Render SDO data table with groups
   * Group name: an entry whose id is null/empty
   * Items: entries following a group, until next group
   * @param {boolean} [defaultCollapsed=false] - Default collapse state of groups, default to false
   */
  _renderSdoTable(defaultCollapsed = false) {
    const tbody = this.el.sdoTableBody;
    if (!tbody) return;
    tbody.innerHTML = "";

    // Check if the list is empty
    if (!this.doList || this.doList.length === 0) {
      const tr = document.createElement("tr");
      const td = document.createElement("td");
      td.colSpan = 6;
      td.className = "sdo-table-empty";
      td.textContent = "暂无数据";
      tr.appendChild(td);
      tbody.appendChild(tr);
      return;
    }

    // Parse groups: entries with empty id are group names, subsequent entries belong to the group
    const groups = []; // { name: string, items: ServiceDataObject[] }[]
    let currentGroup = null; // { name: string, items: ServiceDataObject[] } | null

    this.doList.forEach((doObj) => {
      const idEmpty = doObj.id === null || doObj.id === undefined || doObj.id === "";

      if (idEmpty) {
        // Group name
        currentGroup = {
          name: doObj.name || "(未命名)",
          items: [],
        };
        groups.push(currentGroup);
      } else {
        // Data item of group
        if (!currentGroup) {
          // If there is no preceding group name, create a default group
          currentGroup = {
            name: "(未分组)",
            items: [],
          };
          groups.push(currentGroup);
        }
        currentGroup.items.push(doObj);
      }
    });

    // Render each group
    groups.forEach((group) => {
      if (!this.sdoGroupCollapseStates.has(group.name)) {
        this.sdoGroupCollapseStates.set(group.name, defaultCollapsed);
      }
      const isCollapsed = this.sdoGroupCollapseStates.get(group.name) === true;

      /* Group name row */
      const groupTr = document.createElement("tr");
      groupTr.className = "sdo-group-row" + (isCollapsed ? " collapsed" : "");
      groupTr.dataset.group = group.name;

      const iconTd = document.createElement("td");
      iconTd.colSpan = 6;
      iconTd.innerHTML = `<span class="group-icon">▼</span>${group.name} (${group.items.length})`;
      groupTr.appendChild(iconTd);

      /* Add event to group row */
      bindTapEvents(groupTr, {
        onClick: (e) => {
          const collapsed = this.sdoGroupCollapseStates.get(group.name) === true;
          const next = !collapsed;
          this.sdoGroupCollapseStates.set(group.name, next);
          this._setSingleSdoGroupCollapsed(group.name, next);
        },

        onDoubleClick: (e) => {
          this._openSdoGroupWindow();
        },

        onLongPress: (e) => {
          this._openSdoGroupWindow();
        },
      });

      tbody.appendChild(groupTr);

      /* Data item row of group */
      group.items.forEach((item) => {
        const tr = document.createElement("tr");
        tr.className = "sdo-item-row" + (isCollapsed ? " hidden" : "");
        tr.dataset.id = item.id;

        /* ID */
        const idTd = document.createElement("td");
        idTd.textContent = item.id ?? "";
        tr.appendChild(idTd);

        /* Name */
        const nameTd = document.createElement("td");
        nameTd.textContent = item.name ?? "";
        tr.appendChild(nameTd);

        /* Value */
        const valueTd = document.createElement("td");
        valueTd.textContent = item.value ?? "";
        valueTd.className = "sdo-value-cell";
        tr.appendChild(valueTd);

        /* Unit */
        const unitTd = document.createElement("td");
        unitTd.textContent = item.unit ?? "";
        tr.appendChild(unitTd);

        /* DataType */
        const typeTd = document.createElement("td");
        typeTd.textContent = item.dataType ? item.dataType.name : "";
        tr.appendChild(typeTd);

        /* Permission (RW) */
        const rwTd = document.createElement("td");
        rwTd.textContent = item.permission;
        tr.appendChild(rwTd);

        /* Add event to row */
        bindTapEvents(tr, {
          onClick: (e) => {
            if (!this.isConnected || !this.ws) {
              this._addMessage("未连接诊断仪，无法读取", "error");
              return;
            }
            if (!item.permission.includes("R")) {
              this._addMessage("权限不足，无法读取", "warning");
              return;
            }
            this._readSdo(item);
          },

          onDoubleClick: (e) => {
            if (e?.target?.classList?.contains("sdo-value-cell")) {
              if (!this.isConnected || !this.ws) {
                this._addMessage("未连接诊断仪，无法编辑", "error");
                return;
              }
              this._openSdoEditWindow(item, false);
            } else {
              this._openSdoGroupWindow();
            }
          },

          onLongPress: (e) => {
            if (e?.target?.classList?.contains("sdo-value-cell")) {
              if (!this.isConnected || !this.ws) {
                this._addMessage("未连接诊断仪，无法编辑", "error");
                return;
              }
              this._openSdoEditWindow(item, false);
            } else {
              this._openSdoGroupWindow();
            }
          },
        });

        tbody.appendChild(tr);
      });
    });
  }

  /**
   * Open SDO group manager window
   */
  _openSdoGroupWindow() {
    if (!this.doList || this.doList.length === 0) {
      alert("暂无数据");
      return;
    }

    this._setBackgroundScroll(false);

    this.el.sdoGroupOverlay.classList.add("active");
  }

  /**
   * Close SDO group manager window
   */
  _closeSdoGroupWindow() {
    this._setBackgroundScroll(true);

    this.el.sdoGroupOverlay.classList.remove("active");
  }

  /**
   * Update the Value cell of a specified SDO row
   * @param {ServiceDataObject} doObj - The data object to update
   * @param {string} value - The new value to update
   * @param {boolean} error - True if the update value is error
   */
  _updateSdoRow(doObj, value, error = false) {
    const tbody = this.el.sdoTableBody;
    if (!tbody) return;

    const tr = tbody.querySelector(`tr.sdo-item-row[data-id="${doObj.id}"]`);
    if (!tr) return;

    const valueCell = tr.querySelector(".sdo-value-cell");
    if (!valueCell) return;

    valueCell.textContent = value;
    valueCell.classList.toggle("error", error);
  }

  /**
   * Open SDO edit window
   * @param {ServiceDataObject} doObj - Target data object
   * @param {boolean} refresh - True to just refresh, false to open the window
   */
  async _openSdoEditWindow(doObj, refresh = false) {
    if (!doObj || !doObj.dataType) {
      alert("该条目无法编辑");
      return;
    }

    if (refresh) {
      this.el.sdoEditInputContainer.innerHTML = "";
      this.el.sdoEditError.textContent = "";
      this.el.sdoEditConfirmBtn.disabled = true;
      this.el.sdoEditQuickWriteBtn.disabled = true;
      this.editingDoObj = null;
      this.editingSdoControl = null;
      this.editingSdoValidate = null;
    } else {
      this._setBackgroundScroll(false);

      this.el.sdoEditOverlay.classList.add("active");
    }

    let status = SdoClientResStatus.OK;
    if (doObj.permission.includes("R")) {
      status = await this._readSdo(doObj);
    }

    this.el.sdoEditId.textContent = doObj.id;
    this.el.sdoEditName.textContent = doObj.name;
    this.el.sdoEditIndex.textContent = `${doObj.index}-${doObj.subindex}`;
    this.el.sdoEditDataType.textContent = doObj.dataType.name;
    this.el.sdoEditDataPosition.textContent = doObj.dataPosition;
    this.el.sdoEditDataBit.textContent = doObj.dataBit;
    this.el.sdoEditFactor.textContent = doObj.factor;
    this.el.sdoEditOffset.textContent = doObj.offset;
    this.el.sdoEditDataRange.textContent = doObj.dataRange;
    this.el.sdoEditPermission.textContent = doObj.permission;
    this.el.sdoEditUnit.textContent = doObj.unit;
    this.el.sdoEditNote.textContent = doObj.note;
    this.el.sdoEditValue.textContent = doObj.value;
    this.el.sdoEditData.textContent = doObj.data;

    this._createSdoEditInput(doObj);
    if (status !== SdoClientResStatus.OK) {
      this.el.sdoEditError.textContent = "更新条目失败";
      if (this.editingSdoControl) {
        this.editingSdoControl.disabled = true;
      }
      return;
    }

    // Check permission
    if (doObj.permission.includes("QW")) {
      this.el.sdoEditQuickWriteBtn.disabled = false;
    }

    if (!doObj.permission.includes("W")) {
      if (this.editingSdoControl) {
        this.editingSdoControl.disabled = true;
      }
      return;
    }

    /* Initial validation */
    if (this.editingSdoValidate) {
      this.editingSdoValidate();
    }

    // Focus on input
    if (this.editingSdoControl) {
      setTimeout(() => {
        if (this.editingSdoControl) this.editingSdoControl.focus();
      }, 100);
    }
  }

  /**
   * Close SDO edit window
   */
  _closeSdoEditWindow() {
    this._setBackgroundScroll(true);

    const info = this.el.sdoEditOverlay.querySelector(".sdo-edit-info");
    if (info) info.scrollTop = 0;
    this.el.sdoEditOverlay.classList.remove("active");
    this.el.sdoEditInputContainer.innerHTML = "";
    this.el.sdoEditError.textContent = "";
    this.el.sdoEditConfirmBtn.disabled = true;
    this.el.sdoEditQuickWriteBtn.disabled = true;
    this.editingDoObj = null;
    this.editingSdoControl = null;
    this.editingSdoValidate = null;
  }

  /**
   * Create input control based on data type
   * @param {ServiceDataObject} doObj - Target data object
   */
  _createSdoEditInput(doObj) {
    /**
     * Generate integer validation function
     * @param {number} bytes - Number of bytes
     * @param {boolean} isSigned - Whether it's signed
     * @returns {Function} Validation function
     */
    const _makeIntValidate = (bytes, isSigned) => {
      const bits = bytes * 8;
      let min, max;
      if (isSigned) {
        min = -Math.pow(2, bits - 1);
        max = Math.pow(2, bits - 1) - 1;
      } else {
        min = 0;
        max = Math.pow(2, bits) - 1;
      }

      return (v) => {
        const s = String(v).trim();
        if (s === "") return "请输入值";

        if (!/^-?\d+$/.test(s)) return "必须是整数";
        const n = Number(s);
        if (!Number.isInteger(n)) return "必须是整数";
        if (n < min || n > max) return `有效范围: ${min} ~ ${max}`;
        return "";
      };
    };

    const container = this.el.sdoEditInputContainer;
    container.innerHTML = "";

    const category = doObj.dataType.category;
    const signed = doObj.dataType.signed;
    const size = doObj.dataType.size;

    const configs = {
      BOOL: {
        tag: "select",
        options: [
          { value: "true", label: "true (1)" },
          { value: "false", label: "false (0)" },
        ],
        default: doObj.value,
      },
      BYTE: {
        tag: "input",
        attrs: {
          type: "text",
          inputmode: "numeric",
          placeholder: signed ? "-128 ~ 127" : "0 ~ 255",
        },
        default: doObj.value,
        validate: _makeIntValidate(size, signed),
      },
      WORD: {
        tag: "input",
        attrs: {
          type: "text",
          inputmode: "numeric",
          placeholder: signed ? "-32768 ~ 32767" : "0 ~ 65535",
        },
        default: doObj.value,
        validate: _makeIntValidate(size, signed),
      },
      DWORD: {
        tag: "input",
        attrs: {
          type: "text",
          inputmode: "numeric",
          placeholder: signed ? "-2147483648 ~ 2147483647" : "0 ~ 4294967295",
        },
        default: doObj.value,
        validate: _makeIntValidate(size, signed),
      },
      REAL: {
        tag: "input",
        attrs: {
          type: "text",
          inputmode: "decimal",
          placeholder: "浮点数，如 3.14",
        },
        default: doObj.value,
        validate: (v) => {
          const s = String(v).trim();
          if (s === "") return "请输入值";
          // Suport scientific notation
          if (!/^-?\d+(\.\d+)?([eE][+-]?\d+)?$/.test(s)) {
            return "必须是有效的数字（如 3.14、-2.5、1.2e-3）";
          }
          const n = Number(s);
          if (!Number.isFinite(n)) return "数值超出范围";
          return "";
        },
      },
      TIME: {
        tag: "input",
        attrs: {
          type: "text",
          inputmode: "numeric",
          placeholder: "0 ~ 4294967295 (ms)",
        },
        default: doObj.value,
        validate: _makeIntValidate(size, signed),
      },
    };

    const config = configs[category];
    if (!config) {
      container.innerHTML = `<div style="color:#ef5350;">不支持的数据类型 ${doObj.dataType.name}</div>`;
      this.el.sdoEditQuickWriteBtn.disabled = true;
      return;
    }

    /* Create input control */
    let control;
    if (config.tag === "select") {
      control = document.createElement("select");
      config.options.forEach((opt) => {
        const option = document.createElement("option");
        option.value = opt.value;
        option.textContent = opt.label;
        control.appendChild(option);
      });
      control.value = config.default;
    } else {
      control = document.createElement("input");
      Object.entries(config.attrs).forEach(([k, v]) => {
        control.setAttribute(k, v);
      });
      control.value = config.default;
    }

    /* Validate function */
    const _validate = () => {
      const val = control.value;
      const errorMsg = config.validate ? config.validate(val) : "";
      this.el.sdoEditError.textContent = errorMsg;
      control.classList.toggle("error", !!errorMsg);
      this.el.sdoEditConfirmBtn.disabled = !!errorMsg;
      return !errorMsg;
    };

    control.addEventListener("input", _validate);
    control.addEventListener("change", _validate);

    /* Enter key to confirm */
    control.addEventListener("keydown", (e) => {
      if (e.key === "Enter") {
        e.preventDefault();
        if (_validate()) this._confirmSdoEdit();
      }
    });

    container.appendChild(control);

    this.editingDoObj = doObj;
    this.editingSdoControl = control;
    this.editingSdoValidate = _validate;
  }

  /**
   * Confirm SDO edit
   */
  async _confirmSdoEdit() {
    try {
      if (!this.editingDoObj) {
        alert("无正在编辑的 SDO");
      }
      if (!this.editingSdoControl) {
        alert("无正在编辑的输入控件");
      }
      if (!this.editingSdoValidate) {
        alert("无输入验证规则");
      }

      if (this.el.sdoEditConfirmBtn.disabled || !this.editingSdoValidate()) {
        alert("输入无效");
      }

      const doObj = this.editingDoObj;
      const value = this.editingSdoControl.value;

      this._closeSdoEditWindow();

      await this._writeSdo(doObj, value);
    } catch (e) {
      console.error("解析失败:", e);
      this._addMessage("解析失败: " + e.message, "error");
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

      if (
        cmd !== SdoClientReqCmd.STOP &&
        cmd !== SdoClientReqCmd.START_CAN_BRG &&
        cmd !== SdoClientReqCmd.STOP_CAN_BRG
      ) {
        if (!this.browserConfirmedSdoFile) {
          reject(new Error("未选择文件"));
          return;
        }
      }

      if (cmd !== SdoClientReqCmd.STOP && cmd !== SdoClientReqCmd.STOP_CAN_BRG) {
        if (!_validateAllInputs([this.el.nodeId])) {
          reject(new Error("请检查地址参数"));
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
          nodeid: parseInt(this.el.nodeId.value.trim(), 16),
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
          nodeid: parseInt(this.el.nodeId.value.trim(), 16),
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
          nodeid: parseInt(this.el.nodeId.value.trim(), 16),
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

      if (cmd === SdoClientReqCmd.START) {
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

  /**
   * Parse the value of a specified SDO
   * @param {ServiceDataObject} doObj - The data object to parse
   * @returns {string|null} - The parsed value
   */
  _parseSdoValue(doObj) {
    let value = null;
    if (doObj.data === undefined || doObj.data === null || doObj.data === "") return value;

    const dataBytes = toBytes(doObj.data, 4, true, false, false);
    if (doObj.dataType.category === "BOOL") {
      const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);
      const dataBit = doObj.dataBit;
      const res = dataBytes.slice(dataFirstByteIndex, dataFirstByteIndex + doObj.dataType.size);
      const view = new DataView(res.buffer, res.byteOffset, res.byteLength);
      value = Boolean((view.getUint8(0) >> dataBit) & 1);
      doObj.value = String(value);
    } else if (doObj.dataType.category === "BYTE") {
      const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);
      const res = dataBytes.slice(dataFirstByteIndex, dataFirstByteIndex + doObj.dataType.size);
      const view = new DataView(res.buffer, res.byteOffset, res.byteLength);
      if (doObj.dataType.signed) {
        value = view.getInt8(0);
      } else {
        value = view.getUint8(0);
        if (typeof doObj.factor === "number" && typeof doObj.offset === "number") {
          value = value * doObj.factor + doObj.offset;
        }
      }
      doObj.value = String(value);
    } else if (doObj.dataType.category === "WORD") {
      const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);
      const res = dataBytes.slice(dataFirstByteIndex, dataFirstByteIndex + doObj.dataType.size);
      const view = new DataView(res.buffer, res.byteOffset, res.byteLength);
      if (doObj.dataType.signed) {
        value = view.getInt16(0, true);
      } else {
        value = view.getUint16(0, true);
        if (typeof doObj.factor === "number" && typeof doObj.offset === "number") {
          value = value * doObj.factor + doObj.offset;
        }
      }
      doObj.value = String(value);
    } else if (doObj.dataType.category === "DWORD") {
      const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);
      const res = dataBytes.slice(dataFirstByteIndex, dataFirstByteIndex + doObj.dataType.size);
      const view = new DataView(res.buffer, res.byteOffset, res.byteLength);
      if (doObj.dataType.signed) {
        value = view.getInt32(0, true);
      } else {
        value = view.getUint32(0, true);
        if (typeof doObj.factor === "number" && typeof doObj.offset === "number") {
          value = value * doObj.factor + doObj.offset;
        }
      }
      doObj.value = String(value);
    } else if (doObj.dataType.category === "REAL") {
      const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);
      const res = dataBytes.slice(dataFirstByteIndex, dataFirstByteIndex + doObj.dataType.size);
      const view = new DataView(res.buffer, res.byteOffset, res.byteLength);
      value = view.getFloat32(0, true).toFixed(6);
      doObj.value = String(value);
    } else if (doObj.dataType.category === "TIME") {
      const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);
      const res = dataBytes.slice(dataFirstByteIndex, dataFirstByteIndex + doObj.dataType.size);
      const view = new DataView(res.buffer, res.byteOffset, res.byteLength);
      value = view.getUint32(0, true);
      doObj.value = String(value);
      const { d, h, m, s, ms } = ms2dhms(value);
      return `${d}天${h}时${m}分${s}.${String(ms).padStart(3, "0")}秒`;
    } else {
      doObj.value = value;
    }

    return value;
  }

  /**
   * Start SDO client
   * @async
   * @return {boolean} True if success, false otherwise
   */
  async _startSdo() {
    try {
      const resp = await this._sendSdoRequest(SdoClientReqCmd.START, null, []);
      if (resp.status === SdoClientResStatus.OK) {
        this._addMessage(`启动 SDO Client 成功`, "success");
        return true;
      } else if (resp.status === SdoClientResStatus.SDOHASRUN) {
        this._addMessage(`已有 SDO Client 运行，若要重新配置参数，请断开后重试 (status=${resp.status})`, "warning");
        alert("已有 SDO Client 运行，若要重新配置参数，请断开后重试");
        return true;
      } else {
        this._addMessage(`启动 SDO Client 失败 (status=${resp.status})`, "error");
        return false;
      }
    } catch (e) {
      this._addMessage("启动 SDO Client 异常: " + e.message, "error");
      console.error("启动 SDO Client 异常:", e);
      return false;
    }
  }

  /**
   * Stop SDO client
   * @async
   * @return {boolean} True if success, false otherwise
   */
  async _stopSdo() {
    try {
      const resp = await this._sendSdoRequest(SdoClientReqCmd.STOP, null, []);
      if (resp.status === SdoClientResStatus.OK) {
        this._addMessage(`停止 SDO Client 成功`, "success");
        return true;
      } else {
        this._addMessage(`停止 SDO Client 失败 (status=${resp.status})`, "error");
        return false;
      }
    } catch (e) {
      this._addMessage("停止 SDO Client 异常: " + e.message, "error");
      console.error("停止 SDO Client 异常:", e);
      return false;
    }
  }

  /**
   * Read an SDO and update the row of table
   * @async
   * @param {ServiceDataObject} doObj - The target data object
   * @returns {SdoClientResStatus} Response status
   */
  async _readSdo(doObj) {
    try {
      this._addMessage(`读取: ${doObj.name} (${doObj.index}-${doObj.subindex})`, "info");

      const resp = await this._sendSdoRequest(SdoClientReqCmd.READ, doObj, []);
      if (resp.status === SdoClientResStatus.OK) {
        doObj.data = resp.data;
        doObj.value = null;
        this._addMessage(`读取成功 (data=${resp.data})`, "success");
        this._updateSdoRow(doObj, this._parseSdoValue(doObj), false);
      } else if (resp.status === SdoClientResStatus.TIMEOUT) {
        doObj.data = null;
        doObj.value = null;
        this._addMessage(`读取超时 (status=${resp.status})`, "error");
        this._updateSdoRow(doObj, "Timeout", true);
      } else {
        doObj.data = null;
        doObj.value = null;
        this._addMessage(`读取失败 (status=${resp.status})`, "error");
        this._updateSdoRow(doObj, "Error", true);
      }
      return resp.status;
    } catch (e) {
      this._addMessage("读取异常: " + e.message, "error");
      console.error("读取异常:", e);
      return SdoClientResStatus.FAIL;
    }
  }

  /**
   * Read all SDO and update the table
   * @async
   * @param {ServiceDataObject} doObj - The target data object
   * @returns {boolean} True if success, false otherwise
   */
  async _readAllSdo() {
    let ok = true;
    let status = SdoClientResStatus.OK;
    let total = 0;
    let succeed = 0;

    this.isSdoLoading = true;
    this._updateButtons();

    for (const doObj of this.doList) {
      if (!this.isConnected || !this.ws) {
        this._addMessage("中止，连接已断开", "error");
        ok = false;
        break;
      }
      if (doObj.id) {
        if (doObj.permission.includes("R")) {
          status = await this._readSdo(doObj);
        }
        total++;
        if (status === SdoClientResStatus.OK) {
          succeed++;
        } else if (status === SdoClientResStatus.TIMEOUT) {
          ok = false;
          this._addMessage("中止，已超时，请检查总线或设备状态", "error");
          break;
        } else if (status === SdoClientResStatus.SDOCLOSED) {
          ok = false;
          this._addMessage("中止， SDO Client 已关闭, 请选择文件后重试", "error");
          break;
        }
      }
    }

    this.isSdoLoading = false;
    this._updateButtons();

    this._addMessage(
      `读取总数: ${total}, 成功: ${succeed}, 失败: ${total - succeed}`,
      succeed > 0 ? "success" : "error",
    );

    return ok;
  }

  /**
   * Write an SDO and update the row of table
   * @async
   * @param {ServiceDataObject} doObj - The target data object
   * @param {string} value - Value to write(decimal or 0x prefix hex for number, true/false for bool)
   * @returns {boolean} True if success, false otherwise
   */
  async _writeSdo(doObj, value) {
    try {
      this._addMessage(`正在修改: ${doObj.name} (${doObj.index}-${doObj.subindex})`, "info");

      // Read to get last data
      let status = await this._readSdo(doObj);
      if (status == SdoClientResStatus.OK) {
      } else if (status == SdoClientResStatus.TIMEOUT) {
        this._addMessage(`中止，已超时，请检查总线或设备状态`, "error");
        return false;
      } else {
        this._addMessage(`中止，读取最新数据失败`, "error");
        return false;
      }

      if (doObj.data === undefined || doObj.data === null || doObj.data === "") {
        throw new Error(`未读取到 data`);
      }

      // Modify
      let data = null;
      const dataBytes = toBytes(doObj.data, 4, true, false, false);

      if (doObj.dataType.category === "BOOL") {
        const valNum = value === "true" ? 1 : 0;
        const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);
        const dataBit = dataFirstByteIndex * 8 + doObj.dataBit;

        const view = new DataView(dataBytes.buffer, dataBytes.byteOffset, dataBytes.byteLength);
        let number = view.getUint32(0, true);

        if (valNum === 1) {
          number |= 1 << dataBit;
        } else {
          number &= ~(1 << dataBit);
        }

        data = toBytes(number, 4, true, false, false);
      } else if (
        doObj.dataType.category === "BYTE" ||
        doObj.dataType.category === "WORD" ||
        doObj.dataType.category === "DWORD"
      ) {
        let valNum = Number(value);
        const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);

        data = new Uint8Array(dataBytes);
        if (doObj.dataType.signed) {
          data.set(toBytes(valNum, doObj.dataType.size, true, true, false), dataFirstByteIndex);
        } else {
          if (typeof doObj.factor === "number" && typeof doObj.offset === "number") {
            valNum = (valNum - doObj.offset) / (doObj.factor === 0 ? 1 : doObj.factor);
          }
          data.set(toBytes(valNum, doObj.dataType.size, true, false, false), dataFirstByteIndex);
        }
      } else if (doObj.dataType.category === "REAL") {
        const valNum = Number(value);
        const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);

        data = new Uint8Array(dataBytes);
        data.set(toBytes(valNum, doObj.dataType.size, true, false, true), dataFirstByteIndex);
      } else if (doObj.dataType.category === "TIME") {
        const valNum = Number(value);
        const dataFirstByteIndex = parseInt(doObj.dataPosition.replace("BYTE", "")[0], 10);

        data = new Uint8Array(dataBytes);
        data.set(toBytes(valNum, doObj.dataType.size, true, false, false), dataFirstByteIndex);
      } else {
        throw new Error(`不支持的数据类型 (${doObj.dataType.name})`);
      }

      const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
      const writeData = formatHexStr(view.getUint32(0, true).toString(16).toUpperCase(), 4);

      const msg =
        `写入信息:` +
        `\n\t物理值->${doObj.value}` +
        `\n\t原始值->${doObj.data}` +
        `\n\t修改物理值->${value}` +
        `\n\t修改原始值->${writeData}` +
        `\n\t数据类型->${doObj.dataType.name}`;
      this._addMessage(msg, "info");

      if (doObj.data === writeData) {
        this._addMessage("修改值未变化，无需写入", "warning");
        return false;
      }

      // Write
      const resp = await this._sendSdoRequest(SdoClientReqCmd.WRITE, doObj, data);
      if (resp.status === SdoClientResStatus.OK) {
        this._addMessage(`写入成功 (data=${resp.data})`, "success");
      } else if (resp.status == SdoClientResStatus.TIMEOUT) {
        this._addMessage(`写入超时，请检查总线或设备状态`, "error");
        return false;
      } else {
        this._addMessage(`写入失败`, "error");
        return false;
      }

      // Refresh
      status = await this._readSdo(doObj);
      if (status == SdoClientResStatus.OK) {
        this._addMessage(`值已改为: ${doObj.value}`, "success");
        return true;
      } else {
        this._addMessage(`刷新失败`, "error");
        return false;
      }
    } catch (e) {
      this._addMessage("写入异常: " + e.message, "error");
      console.error("写入异常:", e);
      return false;
    }
  }

  /**
   * Quick write an SDO and update the row of table
   * @async
   * @returns {boolean} True if success, false otherwise
   */
  async _quickWriteSdo() {
    const doObj = this.editingDoObj;

    this._closeSdoEditWindow();

    try {
      this._addMessage(`正在快速修改: ${doObj.name} (${doObj.index}-${doObj.subindex})`, "info");

      // Quick Write
      const resp = await this._sendSdoRequest(SdoClientReqCmd.QWRITE, doObj, [0, 0, 0, 0]);
      if (resp.status === SdoClientResStatus.OK) {
        this._addMessage(`快速写入成功 (data=${resp.data})`, "success");
      } else if (resp.status == SdoClientResStatus.TIMEOUT) {
        this._addMessage(`快速写入超时，请检查总线或设备状态`, "error");
        return false;
      } else {
        this._addMessage(`快速写入失败`, "error");
        return false;
      }

      // Refresh
      let status = await this._readSdo(doObj);
      if (status == SdoClientResStatus.OK) {
        this._addMessage(`值已改为: ${doObj.value}`, "success");
        return true;
      } else {
        this._addMessage(`刷新失败`, "error");
        return false;
      }
    } catch (e) {
      this._addMessage("快速写入异常: " + e.message, "error");
      console.error("快速写入异常:", e);
      return false;
    }
  }

  // ============================================================
  //  DBC
  // ============================================================

  /**
   * Rebuild the rawId -> message index from dbcList.
   * Called whenever dbcList changes, so per-frame lookup is O(1).
   */
  _rebuildCanMsgIndex() {
    this.dbcMsgRawIdMap.clear();

    for (const item of this.dbcList) {
      const messages = item.dbc?.data?.messages;
      if (!messages) continue;

      for (const msg of messages) {
        // Just save the first one
        if (this.dbcMsgRawIdMap.has(msg.rawId)) continue;

        this.dbcMsgRawIdMap.set(msg.rawId, {
          msg,
          key: `${item.fileName}:${msg.name}`,
        });
      }
    }
  }

  /**
   * Removes a parsed DBC by index
   * @async
   * @param {number} index - Index of the DBC to be removed
   */
  async _removeDbcByIndex(index) {
    if (index < 0 || index >= this.dbcList.length) return;
    const removed = this.dbcList.splice(index, 1)[0];
    this._addMessage("已移除: " + removed.fileName, "info");

    const prefix = removed.fileName + ":";
    for (const key of Array.from(this.sidePanelGroupCollapseStates.keys())) {
      if (key.startsWith(prefix)) this.sidePanelGroupCollapseStates.delete(key);
    }
    this.dbcMsgOrderList = this.dbcMsgOrderList.filter((k) => !k.startsWith(prefix));

    this._rebuildCanMsgIndex();
    this._renderDbcFileList();
    this._renderSidePanelTable(false);

    if (this.dbcMsgOrderList.length === 0) {
      const ok = await this._stopCanBrg();
      if (ok) {
        this.isCanBrgRunning = false;
        this._updateButtons();
      }
    }
  }

  /**
   * Render DBC file list
   */
  _renderDbcFileList() {
    const container = this.el.dbcFileList;
    if (!container) return;

    container.innerHTML = "";

    if (this.dbcList.length === 0) {
      const empty = document.createElement("div");
      empty.className = "file-browser-empty";
      empty.textContent = "暂无文件";
      container.appendChild(empty);
      return;
    }

    this.dbcList.forEach((dbcObj, index) => {
      const div = document.createElement("div");
      div.className = "file-browser-item";

      const iconSpan = document.createElement("span");
      iconSpan.className = "icon file-icon";
      iconSpan.textContent = "📄";
      div.appendChild(iconSpan);

      const nameSpan = document.createElement("span");
      nameSpan.className = "name";
      nameSpan.textContent = dbcObj.fileName;
      div.appendChild(nameSpan);

      const opSpan = document.createElement("span");
      opSpan.className = "dbc-op-cell";
      const removeBtn = document.createElement("button");
      removeBtn.className = "dbc-remove-btn";
      removeBtn.textContent = "删除";
      removeBtn.addEventListener("click", async (e) => {
        e.stopPropagation();
        await this._removeDbcByIndex(index);
      });
      opSpan.appendChild(removeBtn);
      div.appendChild(opSpan);

      container.appendChild(div);
    });
  }

  /**
   * Parses messages and signals from the parsed DBC list,
   * groups them by message, and refreshes the side panel
   * @param {boolean} [defaultCollapsed=false] - Default collapse state of groups, default to false
   */
  _renderSidePanelTable(defaultCollapsed = false) {
    const tbody = this.el.sidePanelTbody;
    if (!tbody) return;
    tbody.innerHTML = "";
    this.sidePanelRowCache.clear();

    /**
     * @param {Object[]} groups - Grouped data
     * @param {string} groups.key - Group key
     * @param {string} groups.dbcName - DBC name
     * @param {number} groups.message - Message
     * @param {boolean} groups.collapsed - true to collapse, false to expand
     * @param {number|string} groups.size - Actual data size
     * @param {string} groups.data - Actual data
     */
    const groups = [];
    // Order of the groups, Array<`${item.fileName}:${msg.name}`>
    const order = [];

    this.dbcList.forEach((dbcObj) => {
      const messages = dbcObj.dbc?.data?.messages;
      if (!messages) return;
      messages.forEach((message) => {
        const key = `${dbcObj.fileName}:${message.name}`;

        if (!this.sidePanelGroupCollapseStates.has(key)) {
          this.sidePanelGroupCollapseStates.set(key, defaultCollapsed);
        }
        const collapsed = this.sidePanelGroupCollapseStates.get(key) === true;

        groups.push({
          key,
          fileName: dbcObj.fileName,
          message,
          collapsed,
          size: "",
          data: "",
        });
        order.push(key);
      });
    });

    this.dbcMsgOrderList = order;

    if (!groups || groups.length === 0) {
      const tr = document.createElement("tr");
      const td = document.createElement("td");
      td.colSpan = 5;
      td.className = "side-panel-empty";
      td.textContent = "暂无数据";
      tr.appendChild(td);
      tbody.appendChild(tr);
      return;
    }

    groups.forEach((groupObj) => {
      const isCollapsed = groupObj.collapsed;

      /* Group row：message */
      const groupTr = document.createElement("tr");
      groupTr.className = "side-panel-msg-row" + (isCollapsed ? " collapsed" : "");
      groupTr.dataset.key = groupObj.key;

      /* MsgID */
      const msgIdTd = document.createElement("td");
      const iconSpan = document.createElement("span");
      iconSpan.className = "msg-toggle-icon";
      iconSpan.textContent = "▼";
      msgIdTd.appendChild(iconSpan);
      msgIdTd.appendChild(document.createTextNode(formatDbcMsgId(groupObj.message.rawId)));
      groupTr.appendChild(msgIdTd);

      /* Name */
      const nameTd = document.createElement("td");
      nameTd.textContent = groupObj.message.name;
      groupTr.appendChild(nameTd);

      /* DLC */
      const dlcTd = document.createElement("td");
      dlcTd.textContent = groupObj.message.dlc;
      groupTr.appendChild(dlcTd);

      /* Size */
      const sizeTd = document.createElement("td");
      sizeTd.textContent = groupObj.size;
      groupTr.appendChild(sizeTd);

      /* Data */
      const dataTd = document.createElement("td");
      dataTd.className = "side-panel-data-cell";

      const wrapper = document.createElement("div");
      wrapper.className = "side-panel-data-cell-wrapper";

      const indicator = document.createElement("span");
      indicator.className = "side-panel-data-update-indicator";
      indicator.addEventListener("animationend", () => {
        indicator.classList.remove("flash");
      });

      const dataSpan = document.createElement("span");
      dataSpan.className = "side-panel-data-update-text";
      dataSpan.textContent = groupObj.data;

      wrapper.appendChild(indicator);
      wrapper.appendChild(dataSpan);
      dataTd.appendChild(wrapper);
      groupTr.appendChild(dataTd);

      /* Save elements to speed up searches in _updateSidePanelLiveData */
      const cacheEntry = {
        groupTr,
        sizeTd,
        dataSpan,
        indicator,
        signalValueCells: new Map(),
        lastSize: 0,
        lastFlashTime: 0,
        lastDataHex: "",
        lastSignalValues: new Map(),
      };
      this.sidePanelRowCache.set(groupObj.key, cacheEntry);

      /* Add event to group row */
      bindTapEvents(groupTr, {
        onClick: (e) => {
          const key = groupTr.dataset.key;
          const collapsed = this.sidePanelGroupCollapseStates.get(key) === true;
          const next = !collapsed;
          this.sidePanelGroupCollapseStates.set(key, next);
          this._setSingleSidePanelGroupCollapsed(key, next);
        },

        onDoubleClick: (e) => {
          this._openSidePanelGroupWindow();
        },

        onLongPress: (e) => {
          this._openSidePanelGroupWindow();
        },
      });

      tbody.appendChild(groupTr);

      /* Data item row of group: signal */
      if (groupObj.message.signals) {
        groupObj.message.signals.forEach((signal) => {
          const tr = document.createElement("tr");
          tr.className = "side-panel-signal-row" + (isCollapsed ? " hidden" : "");

          /* Name */
          const nameTd = document.createElement("td");
          nameTd.colSpan = 2;
          nameTd.className = "signal-name";
          nameTd.textContent = signal.name;
          tr.appendChild(nameTd);

          /* Value */
          const valueTd = document.createElement("td");
          valueTd.colSpan = 2;
          valueTd.className = "signal-value";
          valueTd.textContent = "";
          tr.appendChild(valueTd);
          /* Save element to speed up search  */
          cacheEntry.signalValueCells.set(signal.name, valueTd);
          cacheEntry.lastSignalValues.set(signal.name, "");

          /* Description */
          const descTd = document.createElement("td");
          descTd.className = "signal-desc";
          descTd.textContent = signal.comment;
          tr.appendChild(descTd);

          /* Add event to row */
          bindTapEvents(tr, {
            onDoubleClick: (e) => {
              if (e?.target?.classList?.contains("signal-value")) {
                this._openSignalDetailWindow(groupObj, signal);
              } else {
                this._openSidePanelGroupWindow();
              }
            },
            onLongPress: (e) => {
              if (e?.target?.classList?.contains("signal-value")) {
                this._openSignalDetailWindow(groupObj, signal);
              } else {
                this._openSidePanelGroupWindow();
              }
            },
          });

          tbody.appendChild(tr);
        });
      }
    });
  }

  /**
   * Set single side panel group collapse state
   * @param {string} key - Group key
   * @param {boolean} collapsed - true to collapse, false to expand
   */
  _setSingleSidePanelGroupCollapsed(key, collapsed) {
    const tbody = this.el.sidePanelTbody;
    if (!tbody) return;

    const groupTr = tbody.querySelector(`tr.side-panel-msg-row[data-key="${key}"]`);
    if (!groupTr) return;

    // Switch the arrow direction of the group row
    groupTr.classList.toggle("collapsed", collapsed);

    // From the group row down, until the next group row or the end, all belong to the group
    let sibling = groupTr.nextElementSibling;
    while (sibling && !sibling.classList.contains("side-panel-msg-row")) {
      if (sibling.classList.contains("side-panel-signal-row")) {
        sibling.classList.toggle("hidden", collapsed);
      }
      sibling = sibling.nextElementSibling;
    }
  }

  /**
   * Set all side panel group collapse states
   * @param {boolean} collapsed - true to collapse, false to expand
   */
  _setAllSidePanelGroupsCollapsed(collapsed) {
    const tbody = this.el.sidePanelTbody;
    if (!tbody) return;

    tbody.querySelectorAll("tr.side-panel-msg-row").forEach((groupTr) => {
      const key = groupTr.dataset.key;
      this.sidePanelGroupCollapseStates.set(key, collapsed);
      groupTr.classList.toggle("collapsed", collapsed);
    });

    tbody.querySelectorAll("tr.side-panel-signal-row").forEach((tr) => {
      tr.classList.toggle("hidden", collapsed);
    });
  }

  /**
   * Decode the received CAN frame and update the real-time data of the side panel
   * (only update the message group corresponding to the frame)
   * @param {object} frame - CAN frame
   * @property {number} frame.ff - FF bit (0: standard frame, 1: extended frame)
   * @property {number} [frame.rtr] - RTR bit(0: data frame, 1: remote frame)
   * @property {number} [frame.dlc] - Data length code (0-8)
   * @property {number} frame.id - CAN identifier
   * @property {Buffer|Uint8Array} [frame.data] - Payload data
   */
  _updateSidePanelLiveData(frame) {
    // const idStr = frame.ff
    //     ? '0x' + frame.id.toString(16).toUpperCase().padStart(8, '0')
    //     : '0x' + frame.id.toString(16).toUpperCase().padStart(3, '0');

    // const dataStr = frame.data
    //     .map(b => b.toString(16).toUpperCase().padStart(2, '0'))
    //     .join(' ');

    // console.log(`CAN: ${idStr} [${frame.dlc}] ${dataStr}`);

    if (frame.rtr !== 0 || frame.dlc <= 0) return;
    if (this.dbcMsgOrderList.length === 0) return;

    const msgRawId =
      frame.ff === 1
        ? (frame.id | 0x80000000) >>> 0 // Convert to an unsigned number
        : frame.id;

    const entry = this.dbcMsgRawIdMap.get(msgRawId);
    if (!entry) return;

    const { msg, key } = entry;

    const signalValues = new Map();
    try {
      const decoded = this.dbcSignalEngine.decodeMessage(msg, frame.data);
      for (const dec of decoded) {
        signalValues.set(dec.sig.name, dec.label ?? (dec.sig.unit ? dec.phys + " " + dec.sig.unit : dec.phys));
      }
    } catch (e) {
      console.warn(`解码失败: ${key}`, e);
      return;
    }

    // Only update the message group corresponding to the frame
    const cache = this.sidePanelRowCache.get(key);
    if (!cache) return;

    // Size (the 4th column)
    const sizeStr = frame.dlc;
    if (cache.lastSize !== sizeStr) {
      cache.lastSize = sizeStr;
      cache.sizeTd.textContent = sizeStr;
    }

    // Data (the 5th column)
    const dataHexStr = formatBytes2Hex(frame.data);
    if (cache.lastDataHex !== dataHexStr) {
      cache.lastDataHex = dataHexStr;
      cache.dataSpan.textContent = dataHexStr;
    }

    // Indicator flash (throttled)
    const now = performance.now();
    if (!cache.lastFlashTime || now - cache.lastFlashTime > this.sidePanelIndicatorFlashInterval) {
      cache.lastFlashTime = now;
      cache.indicator.classList.remove("flash");
      void cache.indicator.offsetWidth;
      cache.indicator.classList.add("flash");
    }

    // signal-value
    for (const [sigName, val] of signalValues) {
      if (cache.lastSignalValues.get(sigName) === val) continue;
      cache.lastSignalValues.set(sigName, val);
      const cell = cache.signalValueCells.get(sigName);
      if (cell) cell.textContent = val;
    }
  }

  /**
   * Open side panel group manager window
   */
  _openSidePanelGroupWindow() {
    const groups = this.dbcMsgOrderList;
    if (groups.length === 0) {
      alert("暂无数据");
      return;
    }

    this._setBackgroundScroll(false);

    this.el.sideGroupOverlay.classList.add("active");
  }

  /**
   * Close side panel group manager window
   */
  _closeSidePanelGroupWindow() {
    this._setBackgroundScroll(true);

    this.el.sideGroupOverlay.classList.remove("active");
  }

  /**
   * Open signal detail window
   * @param {Object} group - Message group object from _renderSidePanelTable
   * @param {Object} signal - Signal item from group.message.signals
   */
  _openSignalDetailWindow(group, signal) {
    const el = this.el;

    el.signalDetailDbcName.textContent = group.fileName;

    el.signalDetailMsgName.textContent = group.message.name;
    el.signalDetailMsgDesc.textContent = group.message.comment;
    el.signalDetailMsgIdDlc.textContent = `${formatDbcMsgId(group.message.rawId)} (${group.message.dlc})`;
    el.signalDetailMsgCycleType.textContent = `${group.message.attrs.GenMsgCycleTime} ms (${group.message.attrs.GenMsgSendType})`;

    el.signalDetailSigName.textContent = signal.name;
    el.signalDetailSigDesc.textContent = signal.comment;
    el.signalDetailSigStartBit.textContent = signal.startBit;
    el.signalDetailSigLength.textContent = signal.length;
    el.signalDetailSigByteOrder.textContent = signal.order;
    el.signalDetailSigDataType.textContent =
      signal.isFloat === 1
        ? "float32"
        : signal.isFloat === 2
          ? "float64"
          : signal.signed
            ? "signed int"
            : "unsigned int";
    el.signalDetailSigScale.textContent = signal.scale;
    el.signalDetailSigOffset.textContent = signal.offset;
    el.signalDetailSigRange.textContent = `${signal.min} ~ ${signal.max}`;
    el.signalDetailSigUnit.textContent = signal.unit;
    el.signalDetailSigValueTable.textContent = signal.valueTable
      ? (el.textContent = Object.entries(signal.valueTable)
          .map(([k, v]) => `${k}:${v}`)
          .join("; "))
      : "";
    el.signalDetailSigMux.textContent = signal.mux ? signal.mux : "";

    this._setBackgroundScroll(false);
    el.signalDetailOverlay.classList.add("active");
  }

  /**
   * Close signal detail window
   */
  _closeSignalDetailWindow() {
    this._setBackgroundScroll(true);
    const info = this.el.signalDetailOverlay.querySelector(".sdo-edit-info");
    if (info) info.scrollTop = 0;
    this.el.signalDetailOverlay.classList.remove("active");
  }

  /**
   * Start CAN bridge
   * @async
   * @return {boolean} True if success, false otherwise
   */
  async _startCanBrg() {
    if (this.dbcMsgOrderList.length === 0) {
      alert("请先选择 DBC 文件");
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
   * Update the currently confirmed SDO file name shown in the interface
   * @param {string|null} name - Name of the confirmed SDO file; null if no file is confirmed, will show '未选择文件'
   */
  _UpdateConfirmedSdoFileName(name) {
    const el = this.el.confirmedSdoFileName;
    const hasFile = name != null && String(name).trim() !== "";
    el.textContent = hasFile ? name : "未选择文件";
    el.classList.toggle("selected", hasFile);
  }

  /**
   * Update buttons status
   */
  _updateButtons() {
    let conn = this.isConnected;
    let isSdoClientStarted = this.isSdoClientStarted;
    let paramDisabled = !conn || isSdoClientStarted;

    this.el.connectBtn.disabled = conn || this.isConnecting;
    this.el.disconnectBtn.disabled = !conn;

    this.el.baudrate.disabled = paramDisabled;
    this.el.nodeId.disabled = paramDisabled;

    this.el.browserDiagSdoFileBtn.disabled = !conn || this.isSdoLoading;
    this.el.browserLocalSdoFileBtn.disabled = !conn || this.isSdoLoading;
    this.el.sdoRefreshAllBtn.disabled = !conn || this.isSdoLoading;

    this.el.sidePanelStartBtn.disabled = this.isCanBrgRunning || !conn;
    this.el.sidePanelStopBtn.disabled = !this.isCanBrgRunning || !conn;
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
