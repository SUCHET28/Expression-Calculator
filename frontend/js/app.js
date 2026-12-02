/**
 * app.js
 * Wires together the calculator UI, C engine API calls, Stack visualizer,
 * calculation history, and theme toggle.
 */
document.addEventListener('DOMContentLoaded', () => {
    const exprInput = document.getElementById('expression-input');
    const clearXBtn = document.getElementById('clear-input-x');
    const calcBtn = document.getElementById('btn-calculate');
    const convertBtn = document.getElementById('btn-convert');
    const errorBanner = document.getElementById('error-banner');
    const errorMsg = document.getElementById('error-message');
    const resInfix = document.getElementById('res-infix');
    const resPostfix = document.getElementById('res-postfix');
    const resAnswer = document.getElementById('res-answer');
    const resStatus = document.getElementById('res-status');
    const resTime = document.getElementById('res-time');
    const historyList = document.getElementById('history-list');
    const clearHistoryBtn = document.getElementById('btn-clear-history');
    const engineBadge = document.getElementById('engine-status-badge');
    const themeToggle = document.getElementById('theme-toggle');
    const themeIcon = document.getElementById('theme-icon');

    window.StackVisualizer.initControls();

    // Theme toggle
    const savedTheme = localStorage.getItem('stackcalc_theme') || 'dark';
    document.documentElement.setAttribute('data-theme', savedTheme);
    themeIcon.innerHTML = savedTheme === 'dark' ? '&#9790;' : '&#9728;';

    themeToggle.addEventListener('click', () => {
        const current = document.documentElement.getAttribute('data-theme');
        const next = current === 'dark' ? 'light' : 'dark';
        document.documentElement.setAttribute('data-theme', next);
        localStorage.setItem('stackcalc_theme', next);
        themeIcon.innerHTML = next === 'dark' ? '&#9790;' : '&#9728;';
    });

    // Check C Engine health
    async function refreshEngineHealth() {
        try {
            const health = await window.StackCalcAPI.checkHealth();
            if (health.cEngineReady) {
                engineBadge.className = 'status-pill status-ok';
                engineBadge.querySelector('.status-text').textContent = 'C Engine Ready';
            } else {
                engineBadge.className = 'status-pill status-error';
                engineBadge.querySelector('.status-text').textContent = 'C Engine Offline';
            }
        } catch {
            engineBadge.className = 'status-pill status-error';
            engineBadge.querySelector('.status-text').textContent = 'Backend Offline';
        }
    }

    function showError(message, infixText, timeMs) {
        errorBanner.classList.remove('hidden');
        errorMsg.textContent = message;
        resInfix.textContent = infixText || '—';
        resPostfix.textContent = '—';
        resAnswer.textContent = 'Error';
        resStatus.textContent = 'Failed';
        resStatus.className = 'meta-badge err';
        resTime.textContent = timeMs != null ? `${timeMs} ms` : '—';
        window.StackVisualizer.clearTrace();
    }

    function showSuccess(data, convertOnly = false) {
        errorBanner.classList.add('hidden');
        resInfix.textContent = data.infix;
        resPostfix.textContent = data.postfix || '—';
        resAnswer.textContent = convertOnly ? '(Convert Only)' : (data.resultText ?? String(data.result));
        resStatus.textContent = convertOnly ? 'Converted' : 'Success';
        resStatus.className = 'meta-badge ok';
        resTime.textContent = data.executionTimeMs != null ? `${data.executionTimeMs} ms` : '—';
        window.StackVisualizer.loadTrace(data.steps, true);
    }

    async function handleEvaluate(convertOnly = false) {
        const expr = exprInput.value;
        try {
            const { data } = convertOnly
                ? await window.StackCalcAPI.convertOnly(expr)
                : await window.StackCalcAPI.calculate(expr);

            if (!data.success) {
                showError(data.error || 'Invalid expression.', expr, data.executionTimeMs);
                return;
            }

            showSuccess(data, convertOnly);
            if (!convertOnly) {
                await loadHistory();
            }
        } catch (err) {
            showError(`Server communication error: ${err.message}`, expr, null);
        }
    }

    function escapeHtml(str) {
        return String(str ?? '')
            .replace(/&/g, '&amp;')
            .replace(/</g, '&lt;')
            .replace(/>/g, '&gt;')
            .replace(/"/g, '&quot;');
    }

    async function loadHistory() {
        try {
            const res = await window.StackCalcAPI.getHistory();
            const items = res.items || [];
            if (!items.length) {
                historyList.innerHTML = '<p class="empty-history">No saved calculations yet.</p>';
                return;
            }

            historyList.innerHTML = items.map((item) => {
                const dateStr = new Date(item.createdAt).toLocaleString();
                return `
                    <div class="history-item">
                        <div class="history-top">
                            <span class="history-expr mono">${escapeHtml(item.infix)}</span>
                            <span class="history-res mono">= ${escapeHtml(item.resultText)}</span>
                        </div>
                        <div class="history-postfix mono">Postfix: ${escapeHtml(item.postfix)}</div>
                        <div class="history-footer">
                            <span>${escapeHtml(dateStr)} &bull; ${item.executionTimeMs ?? 0} ms</span>
                            <div class="history-actions">
                                <button type="button" class="btn-mini btn-reuse" data-expr="${escapeHtml(item.infix)}">Reuse</button>
                                <button type="button" class="btn-mini btn-mini-del" data-id="${escapeHtml(item.id)}">Delete</button>
                            </div>
                        </div>
                    </div>
                `;
            }).join('');

            historyList.querySelectorAll('.btn-reuse').forEach((btn) => {
                btn.addEventListener('click', () => {
                    exprInput.value = btn.dataset.expr;
                    handleEvaluate(false);
                    window.scrollTo({ top: 0, behavior: 'smooth' });
                });
            });

            historyList.querySelectorAll('.btn-mini-del').forEach((btn) => {
                btn.addEventListener('click', async () => {
                    await window.StackCalcAPI.deleteHistoryItem(btn.dataset.id);
                    await loadHistory();
                });
            });
        } catch {
            historyList.innerHTML = '<p class="empty-history">Unable to load history.</p>';
        }
    }

    // Keypad events
    document.querySelectorAll('.key-btn[data-value]').forEach((btn) => {
        btn.addEventListener('click', () => {
            const val = btn.dataset.value;
            const start = exprInput.selectionStart ?? exprInput.value.length;
            const end = exprInput.selectionEnd ?? exprInput.value.length;
            exprInput.value = exprInput.value.slice(0, start) + val + exprInput.value.slice(end);
            exprInput.focus();
            exprInput.setSelectionRange(start + val.length, start + val.length);
        });
    });

    document.querySelector('.key-btn[data-action="clear"]').addEventListener('click', () => {
        exprInput.value = '';
        exprInput.focus();
    });

    clearXBtn.addEventListener('click', () => {
        exprInput.value = '';
        exprInput.focus();
    });

    document.querySelector('.key-btn[data-action="backspace"]').addEventListener('click', () => {
        const start = exprInput.selectionStart ?? exprInput.value.length;
        const end = exprInput.selectionEnd ?? exprInput.value.length;
        if (start !== end) {
            exprInput.value = exprInput.value.slice(0, start) + exprInput.value.slice(end);
            exprInput.setSelectionRange(start, start);
        } else if (start > 0) {
            exprInput.value = exprInput.value.slice(0, start - 1) + exprInput.value.slice(start);
            exprInput.setSelectionRange(start - 1, start - 1);
        }
        exprInput.focus();
    });

    document.querySelectorAll('.preset-chip').forEach((chip) => {
        chip.addEventListener('click', () => {
            exprInput.value = chip.dataset.expr;
            handleEvaluate(false);
        });
    });

    calcBtn.addEventListener('click', () => handleEvaluate(false));
    convertBtn.addEventListener('click', () => handleEvaluate(true));

    exprInput.addEventListener('keydown', (e) => {
        if (e.key === 'Enter') {
            e.preventDefault();
            handleEvaluate(false);
        } else if (e.key === 'Escape') {
            exprInput.value = '';
        }
    });

    clearHistoryBtn.addEventListener('click', async () => {
        if (!confirm('Clear all calculation history?')) return;
        await window.StackCalcAPI.clearHistory();
        await loadHistory();
    });

    // Initial load
    refreshEngineHealth();
    loadHistory();
    handleEvaluate(false);
});
