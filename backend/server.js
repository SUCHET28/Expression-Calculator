const express = require('express');
const cors = require('cors');
const path = require('path');
const calculatorRoutes = require('./routes/calculatorRoutes');

const app = express();
const PORT = process.env.PORT || 3000;
const FRONTEND_DIR = path.resolve(__dirname, '../frontend');

app.use(cors());
app.use(express.json({ limit: '64kb' }));

app.use('/api', calculatorRoutes);

app.use(express.static(FRONTEND_DIR));

app.get('*', (req, res) => {
    res.sendFile(path.join(FRONTEND_DIR, 'index.html'));
});

if (require.main === module) {
    app.listen(PORT, () => {
        console.log(`STACKCALC server running at http://localhost:${PORT}`);
    });
}

module.exports = app;
