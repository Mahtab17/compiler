from flask import Flask, request, jsonify, render_template
from flask_cors import CORS
import subprocess
import os
import re

app = Flask(__name__)
CORS(app)

# =========================
# TOKENIZE (LEXICAL)
# =========================
@app.route("/tokenize", methods=["POST"])
def tokenize_route():
    try:
        data = request.get_json()
        code = data.get("code", "")

        KEYWORDS = {
            "int", "float", "char", "double", "void",
            "if", "else", "while", "for", "return",
            "break", "continue", "main"
        }

        OPERATORS = {
            "==", "!=", "<=", ">=", "&&", "||", "++", "--",
            "+", "-", "*", "/", "%", "=", "<", ">", "!"
        }

        SEPARATORS = {"(", ")", "{", "}", "[", "]", ",", ";"}

        # Remove comments so they don't mess tokenization
        code2 = re.sub(r"/\*[\s\S]*?\*/", " ", code)   # block comments
        code2 = re.sub(r"//.*", " ", code2)            # line comments

        # Token pattern: multi-char ops first, then words/numbers, then single-char tokens
        pattern = r"==|!=|<=|>=|\+\+|--|&&|\|\||[A-Za-z_]\w*|\d+|[()\{\}\[\],;+\-*/%=<>!]"
        parts = re.findall(pattern, code2)

        tokens = []
        for p in parts:
            if p in KEYWORDS:
                ttype = "KEYWORD"
            elif p.isdigit():
                ttype = "NUMBER"
            elif p in OPERATORS:
                ttype = "OPERATOR"
            elif p in SEPARATORS:
                ttype = "SEPARATOR"
            else:
                ttype = "IDENTIFIER"

            tokens.append({"type": ttype, "value": p, "line": 1, "column": 0})

        return jsonify({
            "tokens": tokens,
            "lexical_errors": [],
            "token_info": f"Found {len(tokens)} tokens",
            "explanation": "Tokenization breaks code into keywords, identifiers, numbers, operators, and separators."
        })

    except Exception as e:
        return jsonify({"error": str(e)}), 500


# =========================
# SYNTAX (BASIC)
# =========================
@app.route("/syntax", methods=["POST"])
def syntax_route():
    try:
        data = request.get_json()
        tokens = data.get("tokens", [])

        errors = []

        # main() check
        main_found = False
        for i in range(len(tokens) - 1):
            if tokens[i]["type"] == "KEYWORD" and tokens[i]["value"] == "main":
                if tokens[i + 1]["value"] == "(":
                    main_found = True
                    break
        if not main_found:
            errors.append("No 'main' function found")

        # bracket balance check
        stack = []
        pairs = {"(": ")", "{": "}", "[": "]"}
        closing = set(pairs.values())

        for t in tokens:
            v = t["value"]
            if v in pairs:
                stack.append(v)
            elif v in closing:
                if not stack:
                    errors.append(f"Unmatched closing bracket '{v}'")
                else:
                    expected = pairs[stack.pop()]
                    if v != expected:
                        errors.append(f"Mismatched bracket: expected '{expected}', got '{v}'")

        if stack:
            errors.append("Unmatched opening brackets")

        info = f"Main function: {'Found' if main_found else 'Not found'}, Errors: {len(errors)}"

        return jsonify({
            "syntax_errors": errors,
            "syntax_info": info,
            "explanation": "Syntax analysis checks basic structure like main() and balanced brackets."
        })

    except Exception as e:
        return jsonify({"error": str(e)}), 500


# =========================
# SEMANTIC (FIXED)
# =========================
@app.route("/semantic", methods=["POST"])
def semantic_route():
    try:
        data = request.get_json()
        tokens = data.get("tokens", [])

        declared = set()
        errors = []

        # Collect declared variables: (int|float|char|double) IDENTIFIER
        for i in range(len(tokens) - 1):
            if tokens[i]["type"] == "KEYWORD" and tokens[i]["value"] in ["int", "float", "char", "double"]:
                if tokens[i + 1]["type"] == "IDENTIFIER":
                    declared.add(tokens[i + 1]["value"])

        # Check use-before-declaration ONLY for IDENTIFIER on LHS assignment: name = ...
        for i in range(len(tokens) - 1):
            if tokens[i]["type"] == "IDENTIFIER":
                name = tokens[i]["value"]

                # Ignore main function name
                if name == "main":
                    continue

                # If it's assignment LHS: name = ...
                if tokens[i + 1]["value"] == "=" and name not in declared:
                    errors.append(f"Variable '{name}' used before declaration")

        symbol_table = [{"name": v, "type": "int"} for v in sorted(declared)]
        info = f"Declared variables: {len(declared)}, Errors: {len(errors)}"

        return jsonify({
            "semantic_errors": errors,
            "symbol_table": symbol_table,
            "semantic_info": info,
            "explanation": "Semantic analysis checks that variables are declared before assignment."
        })

    except Exception as e:
        return jsonify({"error": str(e)}), 500


# =========================
# COMMENTS (FLEX lexer.exe)
# =========================
@app.route("/comments", methods=["POST"])
def comments_route():
    try:
        data = request.get_json()
        code = data.get("code", "")

        # lexer.exe must be in project root (one level up from /server)
        base_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
        lexer_path = os.path.join(base_dir, "lexer.exe")

        if not os.path.exists(lexer_path):
            return jsonify({
                "error": "lexer.exe not found in project root. Build it:\nflex lexer.l\n gcc lex.yy.c -o lexer.exe"
            }), 500

        proc = subprocess.run(
            [lexer_path],
            input=code,
            text=True,
            capture_output=True
        )

        if proc.returncode != 0:
            return jsonify({"error": proc.stderr}), 500

        out = proc.stdout

        # Parse markers printed by lexer.l: <<COMMENT line>>...<<END>>
        comments = []
        for m in re.finditer(r"<<COMMENT\s+(\d+)>>(.*?)<<END>>", out, flags=re.S):
            comments.append({
                "line": int(m.group(1)),
                "text": m.group(2)
            })

        comments.sort(key=lambda x: x["line"])

        return jsonify({
            "comments": comments,
            "info": f"Found {len(comments)} comment(s)",
            "explanation": "Detects // and /* */ comments using Flex and returns them with line numbers."
        })

    except Exception as e:
        return jsonify({"error": str(e)}), 500


# =========================
# HOME PAGE
# =========================
@app.route("/")
def index():
    return render_template("index.html")


if __name__ == "__main__":
    print("🚀 C Compiler Visualization Server Starting...")
    print("📍 Server: http://localhost:5000")
    app.run(debug=True, host="0.0.0.0", port=5000)
