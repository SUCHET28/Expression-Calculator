const express = require('express');
const router = express.Router();
const { runCEngine, checkEngineExists } = require('../services/cEngineService');
const historyStore = require('../database/historyStore');

const MAX_EXPR_LENGTH = 1000;

function validateExpressionInput(body) {
    if (!body || typeof body.expression !== 'string') {
        return 'Request body must include an "expression" string.';
    }
    if (body.expression.length > MAX_EXPR_LENGTH) {
        return `Expression exceeds maximum allowed length of ${MAX_EXPR_LENGTH} characters.`;
    }
    return null;
}

router.get('/health', (req, res) => {
    const engineReady = checkEngineExists();
    res.json({
        status: engineReady ? 'ok' : 'degraded',
        cEngineReady: engineReady,
        timestamp: new Date().toISOString()
    });
});

router.post('/calculate', async (req, res) => {
    const validationError = validateExpressionInput(req.body);
    if (validationError) {
        return res.status(400).json({
            success: false,
            infix: req.body?.expression ?? '',
            error: validationError
        });
    }

    try {
        const output = await runCEngine(req.body.expression, false);
        if (!output.success) {
            return res.status(400).json(output);
        }

        const saved = historyStore.addEntry({
            infix: output.infix,
            postfix: output.postfix,
            result: output.result,
            resultText: output.resultText,
            executionTimeMs: output.executionTimeMs
        });

        return res.json({
            ...output,
            historyId: saved.id,
            createdAt: saved.createdAt
        });
    } catch (err) {
        return res.status(500).json({
            success: false,
            infix: req.body.expression,
            error: err.message || 'Internal server error while executing C engine.'
        });
    }
});

router.post('/convert', async (req, res) => {
    const validationError = validateExpressionInput(req.body);
    if (validationError) {
        return res.status(400).json({
            success: false,
            infix: req.body?.expression ?? '',
            error: validationError
        });
    }

    try {
        const output = await runCEngine(req.body.expression, true);
        if (!output.success) {
            return res.status(400).json(output);
        }
        return res.json(output);
    } catch (err) {
        return res.status(500).json({
            success: false,
            infix: req.body.expression,
            error: err.message || 'Internal server error while executing C engine.'
        });
    }
});

router.get('/history', (req, res) => {
    res.json({
        success: true,
        items: historyStore.getAll()
    });
});

router.get('/history/:id', (req, res) => {
    const item = historyStore.getById(req.params.id);
    if (!item) {
        return res.status(404).json({
            success: false,
            error: 'History entry not found.'
        });
    }
    res.json({
        success: true,
        item
    });
});

router.delete('/history/:id', (req, res) => {
    const deleted = historyStore.deleteById(req.params.id);
    if (!deleted) {
        return res.status(404).json({
            success: false,
            error: 'History entry not found.'
        });
    }
    res.json({
        success: true,
        message: 'History entry deleted.'
    });
});

router.delete('/history', (req, res) => {
    historyStore.clearAll();
    res.json({
        success: true,
        message: 'All calculation history cleared.'
    });
});

module.exports = router;
