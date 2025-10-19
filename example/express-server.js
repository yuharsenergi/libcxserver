const express = require('express');
const app = express();
const PORT = 8083;

app.get('/psl', (req, res) => {
    res.send('OK');
});

app.listen(PORT, '0.0.0.0', () => {
    console.log(`Server is running on http://0.0.0.0:${PORT}`);
});