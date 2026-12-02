/**
 * calculator.js
 * Handles API communication with the Express backend (which invokes the C engine).
 * Never evaluates mathematical expressions in JavaScript.
 */
window.StackCalcAPI = (() => {
    const API_BASE = '/api';

    async function checkHealth() {
        const res = await fetch(`${API_BASE}/health`);
        return res.json();
    }

    async function calculate(expression) {
        const res = await fetch(`${API_BASE}/calculate`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ expression })
        });
        const data = await res.json();
        return { status: res.status, data };
    }

    async function convertOnly(expression) {
        const res = await fetch(`${API_BASE}/convert`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ expression })
        });
        const data = await res.json();
        return { status: res.status, data };
    }

    async function getHistory() {
        const res = await fetch(`${API_BASE}/history`);
        return res.json();
    }

    async function deleteHistoryItem(id) {
        const res = await fetch(`${API_BASE}/history/${encodeURIComponent(id)}`, {
            method: 'DELETE'
        });
        return res.json();
    }

    async function clearHistory() {
        const res = await fetch(`${API_BASE}/history`, {
            method: 'DELETE'
        });
        return res.json();
    }

    return {
        checkHealth,
        calculate,
        convertOnly,
        getHistory,
        deleteHistoryItem,
        clearHistory
    };
})();
