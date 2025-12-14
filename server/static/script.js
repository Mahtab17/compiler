// =========================
// GLOBAL STATE
// =========================
let currentOperation = null;
let compilerData = { tokens: [] };

// =========================
// DEMO CODE
// =========================
const demoCode = {
  simple: `int main() {
    int a = 10;
    int b = 20;
    int c = a + b;
    return c;
}`,
  variables: `int main() {
    int x = 5;
    int y = x * 2;
    int z = y + 10;
    return z;
}`,
  ifelse: `int main() {
    int a = 15;
    int b = 10;
    if (a > b) {
        return a;
    } else {
        return b;
    }
}`,
  loop: `int main() {
    int sum = 0;
    for (int i = 1; i <= 5; i++) {
        sum = sum + i;
    }
    return sum;
}`,
  function: `int add(int x, int y) {
    return x + y;
}

int main() {
    int result = add(10, 20);
    return result;
}`,
  errors: `int main() {
    int a = 10;
    b = a + 5;  // b not declared
    return a;
}`,
  comments: `#include <stdio.h>
// single line comment
/*
multi line comment
line 2
*/
int main() {
    // inside main
    printf("Hello"); /* inline block comment */
    return 0;
}`
};

// =========================
// THEME
// =========================
function toggleTheme() {
  const body = document.body;
  const currentTheme = body.getAttribute("data-theme") || "dark";
  const newTheme = currentTheme === "dark" ? "light" : "dark";
  body.setAttribute("data-theme", newTheme);
  localStorage.setItem("theme", newTheme);
}

function loadSavedTheme() {
  const savedTheme = localStorage.getItem("theme") || "dark";
  document.body.setAttribute("data-theme", savedTheme);
}

// =========================
// DEMO LOADER
// =========================
function loadDemoCode() {
  const selectedDemo = document.getElementById("demoSelect").value;
  if (selectedDemo && demoCode[selectedDemo]) {
    document.getElementById("codeInput").value = demoCode[selectedDemo];
    clearResults();
  }
}

// =========================
// UI HELPERS
// =========================
function clearResults() {
  document.querySelectorAll(".operation-item").forEach(item => item.classList.remove("active"));

  document.getElementById("testCase").innerHTML = `
    <div class="test-case-header">
      ------------------------Test case------------------------
    </div>
    <div class="empty-state">
      <div class="empty-icon">⚡</div>
      <div>Run any operation to see results here</div>
    </div>
  `;

  document.getElementById("explanation").innerHTML = `
    <div class="info-box">
      <div class="info-title">Welcome!</div>
      <div class="info-text">
        Available:
        <br>• Tokenize
        <br>• Syntax
        <br>• Semantic
        <br>• Comments (Flex)
      </div>
    </div>
  `;

  document.querySelectorAll(".btn").forEach(btn => {
    btn.classList.remove("active", "completed");
    btn.disabled = false;
  });

  compilerData.tokens = [];
  currentOperation = null;
}

function updateSelectedOperation(operation) {
  document.querySelectorAll(".operation-item").forEach(item => item.classList.remove("active"));

  const operationMap = {
    tokenize: "tokenize",
    syntax: "syntax check",
    semantic: "semantic check",
    comments: "comments"
  };

  const targetText = operationMap[operation];
  document.querySelectorAll(".operation-item").forEach(item => {
    if (item.textContent.trim().toLowerCase() === targetText) {
      item.classList.add("active");
    }
  });
}

function showLoading(operation) {
  const button = document.getElementById(`btn-${operation}`);
  if (!button) return;

  const originalText = button.textContent;
  button.disabled = true;
  button.innerHTML = '<span class="loading"></span> PROCESSING...';
  button.setAttribute("data-original-text", originalText);
}

function resetButton(operation, success = true) {
  const button = document.getElementById(`btn-${operation}`);
  if (!button) return;

  const originalText = button.getAttribute("data-original-text") || button.textContent;
  button.disabled = false;
  button.innerHTML = originalText;

  if (success) button.classList.add("completed", "active");
}

function showError(message) {
  const testCasePanel = document.getElementById("testCase");
  testCasePanel.innerHTML = `
    <div class="test-case-header">------------------------Test case------------------------</div>
    <div class="error-message">
      <strong>❌ Error:</strong><br><br>${escapeHtml(message)}
    </div>
  `;
}

// escape HTML to prevent UI breaking
function escapeHtml(str) {
  return String(str)
    .replaceAll("&", "&amp;")
    .replaceAll("<", "&lt;")
    .replaceAll(">", "&gt;")
    .replaceAll('"', "&quot;")
    .replaceAll("'", "&#039;");
}

// =========================
// BACKEND CALL (MAIN)
// =========================
async function runOperation(operation) {
  const code = document.getElementById("codeInput").value.trim();
  if (!code) {
    showError("Please enter some code first!");
    return;
  }

  currentOperation = operation;
  showLoading(operation);
  updateSelectedOperation(operation);

  try {
    let body = {};

    // TOKENIZE -> send code
    if (operation === "tokenize") {
      body = { code: code };
    }
    // SYNTAX/SEMANTIC -> send tokens
    else if (operation === "syntax" || operation === "semantic") {
      if (!compilerData.tokens || compilerData.tokens.length === 0) {
        throw new Error("Please click TOKENIZE first (tokens are required).");
      }
      body = { tokens: compilerData.tokens };
    }
    // COMMENTS -> send code (Flask runs lexer.exe)
    else if (operation === "comments") {
      body = { code: code };
    } else {
      throw new Error("Unknown operation");
    }

    const resp = await fetch(`http://localhost:5000/${operation}`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(body)
    });

    if (!resp.ok) {
      const errText = await resp.text();
      throw new Error(errText);
    }

    const data = await resp.json();

    // Save tokens after tokenize
    if (operation === "tokenize") {
      compilerData.tokens = data.tokens || [];
    }

    displayResult(operation, data);
    resetButton(operation, true);
  } catch (err) {
    console.error(err);
    showError(err.message);
    resetButton(operation, false);
  }
}

// =========================
// DISPLAY RESULT
// =========================
function displayResult(operation, data) {
  const testCasePanel = document.getElementById("testCase");
  const explanationPanel = document.getElementById("explanation");

  let resultHtml = `<div class="test-case-header">------------------------Test case------------------------</div>`;
  let explanationHtml = "";

  if (operation === "tokenize") {
    const tokens = data.tokens || [];
    const lexErrors = data.lexical_errors || [];

    resultHtml += `
      <div class="result-display">
        <strong>Tokens Found:</strong><br><br>
        ${tokens.length ? tokens.map(t =>
          `<span style="color: var(--accent-cyan);">[${escapeHtml(t.type)}]</span> ${escapeHtml(t.value)} (L${t.line}, C${t.column})`
        ).join("<br>") : "No tokens"}
        <br><br>
        <div class="info-section"><strong>Info:</strong> ${escapeHtml(data.token_info || "")}</div>
      </div>
    `;

    if (lexErrors.length) {
      resultHtml += `
        <div class="error-message">
          <strong>Lexical Errors:</strong><br><br>
          ${lexErrors.map(e => escapeHtml(e)).join("<br>")}
        </div>
      `;
    }

    explanationHtml = `
      <div class="info-box">
        <div class="info-title">Tokenization</div>
        <div class="info-text">${escapeHtml(data.explanation || "")}</div>
      </div>
    `;
  }

  else if (operation === "syntax") {
    const errs = data.syntax_errors || [];
    const ok = errs.length === 0;

    resultHtml += `
      <div class="${ok ? "success-message" : "error-message"}">
        <strong>Syntax Analysis Result:</strong><br><br>
        ${ok ? "✅ Syntax is valid!" : "❌ Syntax errors found:"}
        ${ok ? "" : "<br>" + errs.map(e => escapeHtml(e)).join("<br>")}
        <br><br>
        <div class="info-section"><strong>Info:</strong> ${escapeHtml(data.syntax_info || "")}</div>
      </div>
    `;

    explanationHtml = `
      <div class="info-box">
        <div class="info-title">Syntax Analysis</div>
        <div class="info-text">${escapeHtml(data.explanation || "")}</div>
      </div>
    `;
  }

  else if (operation === "semantic") {
    const errs = data.semantic_errors || [];
    const ok = errs.length === 0;

    resultHtml += `
      <div class="${ok ? "success-message" : "error-message"}">
        <strong>Semantic Analysis Result:</strong><br><br>
        ${ok ? "✅ No semantic errors found!" : "❌ Semantic errors found:"}
        ${ok ? "" : "<br>" + errs.map(e => escapeHtml(e)).join("<br>")}
        <br><br>
        <div class="info-section"><strong>Info:</strong> ${escapeHtml(data.semantic_info || "")}</div>
      </div>
    `;

    // show symbol table (optional)
    const sym = data.symbol_table || [];
    if (sym.length) {
      resultHtml += `
        <div class="result-display">
          <strong>Symbol Table:</strong><br><br>
          <div class="assembly-code">${
            sym.map(s => `${s.name} : ${s.type}`).join("\n")
          }</div>
        </div>
      `;
    }

    explanationHtml = `
      <div class="info-box">
        <div class="info-title">Semantic Analysis</div>
        <div class="info-text">${escapeHtml(data.explanation || "")}</div>
      </div>
    `;
  }

  else if (operation === "comments") {
    const comments = data.comments || [];

    resultHtml += `
      <div class="result-display">
        <strong>Detected Comments:</strong><br><br>
        <div class="assembly-code">${
          comments.length
            ? comments.map(c => `Line ${c.line}: ${c.text}`).join("\n\n")
            : "No comments found."
        }</div>
        <div class="info-section"><strong>Info:</strong> ${escapeHtml(data.info || "")}</div>
      </div>
    `;

    explanationHtml = `
      <div class="info-box">
        <div class="info-title">Comment Detection (Flex)</div>
        <div class="info-text">${escapeHtml(data.explanation || "")}</div>
      </div>
    `;
  }

  testCasePanel.innerHTML = resultHtml;
  explanationPanel.innerHTML = explanationHtml;
}

// =========================
// INIT
// =========================
document.addEventListener("DOMContentLoaded", () => {
  loadSavedTheme();

  // preload demo comments
  const demoSelect = document.getElementById("demoSelect");
  const codeInput = document.getElementById("codeInput");

  if (demoSelect && codeInput) {
    demoSelect.value = "comments";
    codeInput.value = demoCode.comments;
  }

  console.log("Frontend ready: calls Flask backend at http://localhost:5000");
});

// =========================
// LOADING SPINNER CSS (injected)
// =========================
const spinnerStyle = document.createElement("style");
spinnerStyle.textContent = `
.loading {
  display: inline-block;
  width: 16px;
  height: 16px;
  border: 2px solid rgba(0, 0, 0, 0.3);
  border-radius: 50%;
  border-top-color: #000;
  animation: spin 1s ease-in-out infinite;
  margin-right: 8px;
}
@keyframes spin { to { transform: rotate(360deg); } }
`;
document.head.appendChild(spinnerStyle);
