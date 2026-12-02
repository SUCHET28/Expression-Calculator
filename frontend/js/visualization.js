/**
 * visualization.js
 * Renders the interactive Stack visualization and step-by-step table
 * using ONLY the execution trace returned by the C engine.
 */
window.StackVisualizer = (() => {
    let steps = [];
    let currentIndex = -1;
    let playTimer = null;

    const els = {
        stepCounter: () => document.getElementById('viz-step-counter'),
        phase: () => document.getElementById('viz-phase'),
        opBadge: () => document.getElementById('viz-op-badge'),
        topLabel: () => document.getElementById('stack-top-label'),
        stackContainer: () => document.getElementById('stack-container'),
        token: () => document.getElementById('viz-token'),
        postfix: () => document.getElementById('viz-postfix'),
        intermediate: () => document.getElementById('viz-intermediate'),
        explanation: () => document.getElementById('viz-explanation'),
        progressFill: () => document.getElementById('viz-progress-fill'),
        tableBody: () => document.getElementById('trace-table-body'),
        btnFirst: () => document.getElementById('btn-first'),
        btnPrev: () => document.getElementById('btn-prev'),
        btnPlay: () => document.getElementById('btn-play'),
        btnNext: () => document.getElementById('btn-next'),
        btnLast: () => document.getElementById('btn-last'),
        speedSelect: () => document.getElementById('speed-select')
    };

    function parseStackString(stackStr) {
        if (!stackStr || stackStr === '[]') {
            return [];
        }
        const inner = stackStr.slice(1, -1).trim();
        if (!inner) return [];
        return inner.split(',').map((item) => item.trim());
    }

    function escapeHtml(str) {
        return String(str ?? '')
            .replace(/&/g, '&amp;')
            .replace(/</g, '&lt;')
            .replace(/>/g, '&gt;')
            .replace(/"/g, '&quot;');
    }

    function renderTraceTable() {
        const tbody = els.tableBody();
        if (!steps.length) {
            tbody.innerHTML = '<tr><td colspan="7" class="empty-table-cell">No execution trace yet. Evaluate an expression above.</td></tr>';
            return;
        }

        tbody.innerHTML = steps.map((s, idx) => {
            const phaseLabel = s.phase === 'conversion' ? 'Infix → Postfix' : 'Postfix Eval';
            const postOrRes = s.intermediateResult ? `Result: ${s.intermediateResult}` : (s.postfix || '—');
            return `
                <tr data-step-idx="${idx}">
                    <td class="mono">${s.step}</td>
                    <td>${phaseLabel}</td>
                    <td class="mono">${escapeHtml(s.token)}</td>
                    <td class="mono accent-cyan">${escapeHtml(s.stack)}</td>
                    <td><span class="op-badge op-${escapeHtml(s.operation)}">${escapeHtml(s.operation)}</span></td>
                    <td class="mono">${escapeHtml(postOrRes)}</td>
                    <td>${escapeHtml(s.explanation)}</td>
                </tr>
            `;
        }).join('');

        tbody.querySelectorAll('tr[data-step-idx]').forEach((row) => {
            row.addEventListener('click', () => {
                stopPlayback();
                goToStep(Number(row.dataset.stepIdx));
            });
        });
    }

    function renderCurrentStep() {
        if (!steps.length || currentIndex < 0) {
            els.stepCounter().textContent = 'Step 0 / 0';
            els.phase().textContent = 'Waiting for expression...';
            els.opBadge().textContent = 'IDLE';
            els.opBadge().className = 'op-badge';
            els.topLabel().textContent = 'top = -1 (EMPTY)';
            els.stackContainer().innerHTML = '<div class="stack-empty-placeholder">Stack is empty</div>';
            els.token().textContent = '—';
            els.postfix().textContent = '—';
            els.intermediate().textContent = '—';
            els.explanation().textContent = 'Enter an expression and click = to watch the C Stack in action.';
            els.progressFill().style.width = '0%';
            updateControls();
            return;
        }

        const step = steps[currentIndex];
        els.stepCounter().textContent = `Step ${currentIndex + 1} / ${steps.length}`;
        els.phase().textContent = step.phase === 'conversion'
            ? 'Phase 1: Infix → Postfix (Operator Stack)'
            : 'Phase 2: Postfix Evaluation (Operand Stack)';

        const badge = els.opBadge();
        badge.textContent = step.operation;
        badge.className = `op-badge op-${step.operation}`;

        const stackItems = parseStackString(step.stack);
        els.topLabel().textContent = stackItems.length === 0
            ? 'top = -1 (EMPTY)'
            : `top = ${stackItems.length - 1} (size: ${stackItems.length})`;

        const container = els.stackContainer();
        if (stackItems.length === 0) {
            container.innerHTML = '<div class="stack-empty-placeholder">Stack is empty</div>';
        } else {
            container.innerHTML = stackItems.map((val, idx) => {
                const isTop = idx === stackItems.length - 1;
                return `<div class="stack-item ${isTop ? 'is-top' : ''}">${escapeHtml(val)}</div>`;
            }).join('');
        }

        els.token().textContent = step.token || '—';
        els.postfix().textContent = step.postfix || '—';
        els.intermediate().textContent = step.intermediateResult || '—';
        els.explanation().textContent = step.explanation || '';

        const pct = ((currentIndex + 1) / steps.length) * 100;
        els.progressFill().style.width = `${pct}%`;

        // Highlight active row in trace table
        const rows = els.tableBody().querySelectorAll('tr[data-step-idx]');
        rows.forEach((r) => {
            const isActive = Number(r.dataset.stepIdx) === currentIndex;
            r.classList.toggle('active-step-row', isActive);
            if (isActive) {
                r.scrollIntoView({ block: 'nearest', behavior: 'smooth' });
            }
        });

        updateControls();
    }

    function updateControls() {
        const hasSteps = steps.length > 0;
        els.btnFirst().disabled = !hasSteps || currentIndex <= 0;
        els.btnPrev().disabled = !hasSteps || currentIndex <= 0;
        els.btnNext().disabled = !hasSteps || currentIndex >= steps.length - 1;
        els.btnLast().disabled = !hasSteps || currentIndex >= steps.length - 1;
        els.btnPlay().disabled = !hasSteps;
        els.btnPlay().textContent = playTimer ? '⏸ Pause' : '▶ Play';
    }

    function goToStep(idx) {
        if (!steps.length) return;
        currentIndex = Math.max(0, Math.min(idx, steps.length - 1));
        renderCurrentStep();
    }

    function stopPlayback() {
        if (playTimer) {
            clearInterval(playTimer);
            playTimer = null;
        }
        updateControls();
    }

    function togglePlayback() {
        if (!steps.length) return;
        if (playTimer) {
            stopPlayback();
            return;
        }
        if (currentIndex >= steps.length - 1) {
            currentIndex = 0;
            renderCurrentStep();
        }
        const delay = Number(els.speedSelect().value) || 700;
        playTimer = setInterval(() => {
            if (currentIndex >= steps.length - 1) {
                stopPlayback();
                return;
            }
            goToStep(currentIndex + 1);
        }, delay);
        updateControls();
    }

    function loadTrace(newSteps, autoPlay = true) {
        stopPlayback();
        steps = Array.isArray(newSteps) ? newSteps : [];
        currentIndex = steps.length > 0 ? 0 : -1;
        renderTraceTable();
        renderCurrentStep();
        if (autoPlay && steps.length > 1) {
            togglePlayback();
        }
    }

    function clearTrace() {
        stopPlayback();
        steps = [];
        currentIndex = -1;
        renderTraceTable();
        renderCurrentStep();
    }

    function initControls() {
        els.btnFirst().addEventListener('click', () => { stopPlayback(); goToStep(0); });
        els.btnPrev().addEventListener('click', () => { stopPlayback(); goToStep(currentIndex - 1); });
        els.btnNext().addEventListener('click', () => { stopPlayback(); goToStep(currentIndex + 1); });
        els.btnLast().addEventListener('click', () => { stopPlayback(); goToStep(steps.length - 1); });
        els.btnPlay().addEventListener('click', togglePlayback);
        els.speedSelect().addEventListener('change', () => {
            if (playTimer) {
                stopPlayback();
                togglePlayback();
            }
        });
    }

    return {
        initControls,
        loadTrace,
        clearTrace
    };
})();
