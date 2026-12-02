const assert = require('assert');
const http = require('http');
const app = require('../backend/server');
const historyStore = require('../backend/database/historyStore');

function request(port, method, path, body = null) {
    return new Promise((resolve, reject) => {
        const data = body ? JSON.stringify(body) : null;
        const req = http.request({
            hostname: '127.0.0.1',
            port,
            path,
            method,
            headers: data ? {
                'Content-Type': 'application/json',
                'Content-Length': Buffer.byteLength(data)
            } : {}
        }, (res) => {
            let raw = '';
            res.on('data', (chunk) => { raw += chunk; });
            res.on('end', () => {
                try {
                    resolve({ status: res.statusCode, body: JSON.parse(raw) });
                } catch {
                    resolve({ status: res.statusCode, body: raw });
                }
            });
        });
        req.on('error', reject);
        if (data) req.write(data);
        req.end();
    });
}

async function runTests() {
    historyStore.clearAll();
    const server = app.listen(0);
    const port = server.address().port;
    let passed = 0;

    try {
        // 1. Health check
        const health = await request(port, 'GET', '/api/health');
        assert.strictEqual(health.status, 200);
        assert.strictEqual(health.body.cEngineReady, true);
        passed++;

        // 2. Calculate valid expression
        const calc1 = await request(port, 'POST', '/api/calculate', { expression: '(10 + 5) * 2' });
        assert.strictEqual(calc1.status, 200);
        assert.strictEqual(calc1.body.success, true);
        assert.strictEqual(calc1.body.postfix, '10 5 + 2 *');
        assert.strictEqual(calc1.body.result, 30);
        assert.ok(Array.isArray(calc1.body.steps) && calc1.body.steps.length > 0);
        assert.ok(calc1.body.historyId);
        passed++;

        // 3. Convert only
        const conv = await request(port, 'POST', '/api/convert', { expression: '10 + 5 * 2' });
        assert.strictEqual(conv.status, 200);
        assert.strictEqual(conv.body.success, true);
        assert.strictEqual(conv.body.postfix, '10 5 2 * +');
        assert.strictEqual(conv.body.result, null);
        passed++;

        // 4. Division by zero returns 400
        const divZero = await request(port, 'POST', '/api/calculate', { expression: '10 / 0' });
        assert.strictEqual(divZero.status, 400);
        assert.strictEqual(divZero.body.success, false);
        assert.ok(/zero/i.test(divZero.body.error));
        passed++;

        // 5. History endpoints
        const histList = await request(port, 'GET', '/api/history');
        assert.strictEqual(histList.status, 200);
        assert.strictEqual(histList.body.items.length, 1);
        const itemId = histList.body.items[0].id;

        const histOne = await request(port, 'GET', `/api/history/${itemId}`);
        assert.strictEqual(histOne.status, 200);
        assert.strictEqual(histOne.body.item.infix, '(10 + 5) * 2');

        const delOne = await request(port, 'DELETE', `/api/history/${itemId}`);
        assert.strictEqual(delOne.status, 200);

        const histAfterDel = await request(port, 'GET', '/api/history');
        assert.strictEqual(histAfterDel.body.items.length, 0);
        passed++;

        console.log(`All ${passed} Backend API integration test suites passed!`);
    } finally {
        historyStore.clearAll();
        server.close();
    }
}

runTests().catch((err) => {
    console.error('Backend API test failed:', err);
    process.exit(1);
});
