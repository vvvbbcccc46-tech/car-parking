const API = 'http://localhost:8080/api';
const notice = document.querySelector('#notice');

async function request(path, options = {}) {
  const response = await fetch(`${API}${path}`, {
    ...options,
    headers: { 'Content-Type': 'application/json', ...(options.headers || {}) }
  });
  const data = await response.json();
  if (!response.ok) throw new Error(data.error || 'The request could not be completed.');
  return data;
}

function showNotice(message, isError = false) {
  notice.innerHTML = '';
  const box = document.createElement('div');
  box.className = `toast${isError ? ' error' : ''}`;
  box.textContent = message;
  notice.append(box);
  window.setTimeout(() => box.remove(), 4000);
}

function currentUtcDate() {
  const now = new Date();
  return `${now.getUTCFullYear()}-${String(now.getUTCMonth() + 1).padStart(2, '0')}-${String(now.getUTCDate()).padStart(2, '0')}`;
}

function displayTime(value) {
  return value ? value.replace('T', ' ').replace('Z', '') : 'Still parked';
}

document.querySelector('#entry-form').addEventListener('submit', async (event) => {
  event.preventDefault();
  const form = new FormData(event.currentTarget);
  try {
    const record = await request('/entries', { method: 'POST', body: JSON.stringify({ vehicleNumber: form.get('vehicleNumber'), vehicleType: form.get('vehicleType') }) });
    showNotice(`Entry recorded for ${record.vehicleNumber}.`);
    event.currentTarget.reset();
    loadReport();
  } catch (error) { showNotice(error.message, true); }
});

document.querySelector('#exit-form').addEventListener('submit', async (event) => {
  event.preventDefault();
  const form = new FormData(event.currentTarget);
  try {
    const record = await request('/exits', { method: 'POST', body: JSON.stringify({ vehicleNumber: form.get('vehicleNumber') }) });
    showNotice(`Exit recorded. Fee: ${Number(record.fee).toFixed(2)}.`);
    event.currentTarget.reset();
    loadReport();
  } catch (error) { showNotice(error.message, true); }
});

document.querySelector('#search-form').addEventListener('submit', async (event) => {
  event.preventDefault();
  const number = new FormData(event.currentTarget).get('vehicleNumber');
  const container = document.querySelector('#search-results');
  try {
    const records = await request(`/vehicles?number=${encodeURIComponent(number)}`);
    container.replaceChildren();
    if (!records.length) { container.textContent = 'No visits found for this vehicle.'; return; }
    for (const record of records) {
      const item = document.createElement('div');
      item.className = 'result-item';
      item.textContent = `${record.vehicleNumber} · ${record.vehicleType} · ${displayTime(record.entryTime)} → ${displayTime(record.exitTime)} · ${record.fee == null ? 'Fee pending' : Number(record.fee).toFixed(2)}`;
      container.append(item);
    }
  } catch (error) { showNotice(error.message, true); }
});

async function loadReport() {
  const summary = document.querySelector('#report-summary');
  const rows = document.querySelector('#report-rows');
  try {
    const report = await request(`/reports/daily?date=${currentUtcDate()}`);
    rows.replaceChildren();
    summary.textContent = `${report.records.length} visit(s) · Revenue: ${Number(report.revenue).toFixed(2)}`;
    for (const record of report.records) {
      const row = document.createElement('tr');
      for (const value of [record.vehicleNumber, record.vehicleType, displayTime(record.entryTime), displayTime(record.exitTime), record.fee == null ? 'Pending' : Number(record.fee).toFixed(2)]) {
        const cell = document.createElement('td');
        cell.textContent = value;
        row.append(cell);
      }
      rows.append(row);
    }
  } catch (error) {
    summary.textContent = 'Could not load report. Make sure the C++ API is running.';
    showNotice(error.message, true);
  }
}

document.querySelector('#report-button').addEventListener('click', loadReport);
loadReport();
