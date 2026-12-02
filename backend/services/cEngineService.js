const { spawn } = require('child_process');
const path = require('path');
const fs = require('fs');

const EXECUTABLE_NAME = process.platform === 'win32' ? 'stackcalc.exe' : 'stackcalc';
const C_ENGINE_PATH = path.resolve(__dirname, '../../c_engine', EXECUTABLE_NAME);
const DEFAULT_TIMEOUT_MS = 5000;

function checkEngineExists() {
    return fs.existsSync(C_ENGINE_PATH);
}

/**
 * Safely invokes the compiled C executable via child_process.spawn with stdin.
 * Never uses shell evaluation or JavaScript eval().
 */
function runCEngine(expression, convertOnly = false) {
    return new Promise((resolve, reject) => {
        if (!checkEngineExists()) {
            return reject(new Error(`C calculation engine not found at ${C_ENGINE_PATH}. Run 'mingw32-make -C c_engine' first.`));
        }

        if (typeof expression !== 'string') {
            return resolve({
                success: false,
                infix: '',
                error: 'Expression must be a string.',
                executionTimeMs: 0
            });
        }

        const args = ['--stdin'];
        if (convertOnly) {
            args.push('--convert-only');
        }

        const startTime = process.hrtime.bigint();
        const child = spawn(C_ENGINE_PATH, args, {
            shell: false,
            windowsHide: true
        });

        let stdout = '';
        let stderr = '';
        let timedOut = false;

        const timer = setTimeout(() => {
            timedOut = true;
            child.kill('SIGKILL');
        }, DEFAULT_TIMEOUT_MS);

        child.stdout.on('data', (chunk) => {
            stdout += chunk.toString('utf8');
        });

        child.stderr.on('data', (chunk) => {
            stderr += chunk.toString('utf8');
        });

        child.on('error', (err) => {
            clearTimeout(timer);
            reject(new Error(`Failed to start C engine: ${err.message}`));
        });

        child.on('close', () => {
            clearTimeout(timer);
            const endTime = process.hrtime.bigint();
            const executionTimeMs = Number(endTime - startTime) / 1e6;

            if (timedOut) {
                return resolve({
                    success: false,
                    infix: expression,
                    error: 'Calculation timed out in C engine.',
                    executionTimeMs: Number(executionTimeMs.toFixed(3))
                });
            }

            try {
                const parsed = JSON.parse(stdout);
                parsed.executionTimeMs = Number(executionTimeMs.toFixed(3));
                resolve(parsed);
            } catch (parseErr) {
                reject(new Error(`Invalid JSON output from C engine: ${parseErr.message}. Stderr: ${stderr}`));
            }
        });

        child.stdin.write(expression.replace(/[\r\n]+/g, ' ') + '\n');
        child.stdin.end();
    });
}

module.exports = {
    runCEngine,
    checkEngineExists,
    C_ENGINE_PATH
};
