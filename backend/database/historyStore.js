const path = require('path');
const crypto = require('crypto');
const { DatabaseSync } = require('node:sqlite');

const DB_FILE = path.join(__dirname, 'stackcalc.db');
const MAX_HISTORY_ENTRIES = 100;

const db = new DatabaseSync(DB_FILE);

db.exec(`
    CREATE TABLE IF NOT EXISTS calculations (
        id TEXT PRIMARY KEY,
        infix TEXT NOT NULL,
        postfix TEXT NOT NULL,
        result REAL,
        result_text TEXT NOT NULL,
        execution_time_ms REAL,
        created_at TEXT NOT NULL
    )
`);

function mapRow(row) {
    if (!row) return null;
    return {
        id: row.id,
        infix: row.infix,
        postfix: row.postfix,
        result: row.result,
        resultText: row.result_text,
        executionTimeMs: row.execution_time_ms,
        createdAt: row.created_at
    };
}

function getAll() {
    const stmt = db.prepare(`
        SELECT id, infix, postfix, result, result_text, execution_time_ms, created_at
        FROM calculations
        ORDER BY created_at DESC
        LIMIT ?
    `);
    return stmt.all(MAX_HISTORY_ENTRIES).map(mapRow);
}

function getById(id) {
    const stmt = db.prepare(`
        SELECT id, infix, postfix, result, result_text, execution_time_ms, created_at
        FROM calculations
        WHERE id = ?
    `);
    return mapRow(stmt.get(id));
}

function addEntry({ infix, postfix, result, resultText, executionTimeMs }) {
    const entry = {
        id: crypto.randomUUID(),
        infix,
        postfix,
        result,
        resultText,
        executionTimeMs,
        createdAt: new Date().toISOString()
    };

    const insertStmt = db.prepare(`
        INSERT INTO calculations (id, infix, postfix, result, result_text, execution_time_ms, created_at)
        VALUES (?, ?, ?, ?, ?, ?, ?)
    `);
    insertStmt.run(
        entry.id,
        entry.infix,
        entry.postfix,
        entry.result,
        entry.resultText,
        entry.executionTimeMs,
        entry.createdAt
    );

    return entry;
}

function deleteById(id) {
    const stmt = db.prepare('DELETE FROM calculations WHERE id = ?');
    const info = stmt.run(id);
    return info.changes > 0;
}

function clearAll() {
    db.exec('DELETE FROM calculations');
}

module.exports = {
    getAll,
    getById,
    addEntry,
    deleteById,
    clearAll
};
