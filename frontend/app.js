// ============================================================
//  DEVA KIRUBAI COOLBAR — Dashboard JS (Tamil & Industrial UI)
// ============================================================

const SUPABASE_URL = 'https://jtjzzpaeautltudlfnjb.supabase.co';
const SUPABASE_ANON_KEY = 'eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6Imp0anp6cGFlYXV0bHR1ZGxmbmpiIiwicm9sZSI6ImFub24iLCJpYXQiOjE3Nzg0MDY2NTIsImV4cCI6MjA5Mzk4MjY1Mn0.t6TE-aju89pxrHyciI0GdMWD8dfFhk89KEn5eCtIeSU';

let db;
let todayTotal = 0;
let todayCount = 0;
let allData = [];
let currentPage = 1;
const itemsPerPage = 15;
let earningsChart = null;

// ── INIT ──────────────────────────────────────────────────
function init() {
    db = supabase.createClient(SUPABASE_URL, SUPABASE_ANON_KEY);

    initFilters();
    initPagination();

    startClock();
    setMonthName();
    fetchAllStats();
    subscribeRealtime();

    setInterval(fetchAllStats, 1000);
}

// ── CLOCK ─────────────────────────────────────────────────
function startClock() {
    const el = document.getElementById('liveClock');
    function tick() {
        const now = new Date();
        el.textContent = now.toLocaleTimeString('ta-IN', { hour: '2-digit', minute: '2-digit', second: '2-digit' });
    }
    tick();
    setInterval(tick, 1000);
}

function setMonthName() {
    const month = new Date().toLocaleString('ta-IN', { month: 'long', year: 'numeric' });
    document.getElementById('monthName').textContent = month;
}

// ── FETCH ALL STATS ───────────────────────────────────────
async function fetchAllStats() {
    const now = new Date();

    const startOfDay   = new Date(now); startOfDay.setHours(0,0,0,0);
    const startOfWeek  = new Date(now); startOfWeek.setDate(now.getDate() - 6); startOfWeek.setHours(0,0,0,0);
    const startOfMonth = new Date(now.getFullYear(), now.getMonth(), 1);

    const { data, error } = await db
        .from('payments')
        .select('*')
        .gte('created_at', startOfMonth.toISOString())
        .order('id', { ascending: false });

    if (error) { console.error('[Dashboard] Fetch error:', error); return; }
    if (!data) return;

    allData = data;
    const daily   = data.filter(p => new Date(p.created_at) >= startOfDay);
    const weekly  = data.filter(p => new Date(p.created_at) >= startOfWeek);
    const monthly = data;

    setEl('dailyEarning',   formatCurrency(sum(daily)));
    setEl('weeklyEarning',  formatCurrency(sum(weekly)));
    setEl('monthlyEarning', formatCurrency(sum(monthly)));
    setEl('dailyCount', daily.length);

    todayTotal = sum(daily);
    todayCount = daily.length;
    setEl('totalAmount',   formatCurrency(todayTotal));
    setEl('paymentCount',  todayCount);

    if (daily.length > 0) {
        setEl('lastPaymentTime', formatTimeAgo(new Date(daily[0].created_at)));
        setEl('lastAmount', formatCurrency(daily[0].amount));
    }

    renderFeed(daily.slice(0, 15));
    applyFiltersAndRender();
    updateChart(weekly);
    checkESP32Status(data);
}

// ── REALTIME ──────────────────────────────────────────────
function subscribeRealtime() {
    db.channel('payments-live')
        .on('postgres_changes', { event: 'INSERT', schema: 'public', table: 'payments' }, payload => {
            handleNewPayment(payload.new);
        })
        .on('postgres_changes', { event: 'UPDATE', schema: 'public', table: 'payments' }, payload => {
            updateRowStatus(payload.new);
        })
        .subscribe();
}

function handleNewPayment(p) {
    const sound = document.getElementById('notificationSound');
    sound.currentTime = 0;
    sound.play().catch(() => {});

    const amt = parseFloat(p.amount);

    todayTotal += amt;
    todayCount += 1;
    animCount(document.getElementById('totalAmount'), todayTotal - amt, todayTotal, 800, true);
    animCount(document.getElementById('paymentCount'), todayCount - 1, todayCount, 400, false);
    animCount(document.getElementById('dailyEarning'), todayTotal - amt, todayTotal, 800, true);

    setEl('lastPaymentTime', 'சற்று முன்');
    setEl('lastAmount', formatCurrency(amt));
    setEl('dailyCount', todayCount);

    const feedList = document.getElementById('feedList');
    const empty = feedList.querySelector('.empty-state');
    if (empty) empty.remove();

    const item = document.createElement('div');
    item.className = 'feed-item new';
    item.innerHTML = `
        <div>
            <div class="feed-amount">₹${formatCurrency(p.amount)}</div>
            <div class="feed-source">${p.source || 'UPI'} மூலம்</div>
        </div>
        <div class="feed-time">சற்று முன்</div>
    `;
    feedList.insertBefore(item, feedList.firstChild);
    if (feedList.children.length > 20) feedList.lastElementChild.remove();

    const body = document.getElementById('historyBody');
    const emptyRow = body.querySelector('td[colspan]');
    if (emptyRow) body.innerHTML = '';
    body.insertAdjacentHTML('afterbegin', buildRow(p));

    fetchAllStats();
}

// ── RENDER ────────────────────────────────────────────────
function renderFeed(payments) {
    const el = document.getElementById('feedList');
    if (!payments || payments.length === 0) {
        el.innerHTML = `<div class="empty-state">
            <div class="empty-icon">🤫</div>
            <div>இன்று இன்னும் பரிவர்த்தனைகள் இல்லை.</div>
            <div class="empty-sub" style="font-size:11px; margin-top:4px;">பரிவர்த்தனைகள் இங்கு உடனடியாக தோன்றும்.</div>
        </div>`;
        return;
    }
    el.innerHTML = payments.map(p => `
        <div class="feed-item">
            <div>
                <div class="feed-amount">₹${formatCurrency(p.amount)}</div>
                <div class="feed-source">${p.source || 'UPI'} மூலம்</div>
            </div>
            <div class="feed-time">${formatTimeAgo(new Date(p.created_at))}</div>
        </div>
    `).join('');
}

function renderHistory(payments) {
    const body = document.getElementById('historyBody');
    if (!payments || payments.length === 0) {
        body.innerHTML = `<tr><td colspan="4" class="empty-state">பரிவர்த்தனைகள் எதுவும் இல்லை.</td></tr>`;
        return;
    }
    
    const startIdx = (currentPage - 1) * itemsPerPage;
    const endIdx = startIdx + itemsPerPage;
    const paginated = payments.slice(startIdx, endIdx);
    
    body.innerHTML = paginated.map(p => buildRow(p)).join('');
    
    updatePaginationControls(payments.length);
}

function buildRow(p) {
    const t = new Date(p.created_at).toLocaleTimeString('ta-IN', { hour: '2-digit', minute: '2-digit' });
    const badge = p.announced
        ? '<span class="badge announced">✓ அறிவிக்கப்பட்டது</span>'
        : '<span class="badge pending">⏳ நிலுவையில் உள்ளது</span>';
    return `<tr id="row-${p.id}">
        <td>${t}</td>
        <td class="amount-cell">₹${formatCurrency(p.amount)}</td>
        <td style="color:var(--text-muted);font-size:12px;font-family:'JetBrains Mono',monospace;">${p.transaction_id || '—'}</td>
        <td id="status-${p.id}">${badge}</td>
    </tr>`;
}

function updateRowStatus(p) {
    const el = document.getElementById(`status-${p.id}`);
    if (el) {
        el.innerHTML = p.announced
            ? '<span class="badge announced">✓ அறிவிக்கப்பட்டது</span>'
            : '<span class="badge pending">⏳ நிலுவையில் உள்ளது</span>';
    }
    checkESP32Status(null);
}

// ── NEW FEATURES LOGIC ────────────────────────────────────

function initFilters() {
    document.getElementById('filterStartDate').addEventListener('change', () => { currentPage = 1; applyFiltersAndRender(); });
    document.getElementById('filterEndDate').addEventListener('change', () => { currentPage = 1; applyFiltersAndRender(); });
    document.getElementById('exportBtn').addEventListener('click', exportCSV);
}

function initPagination() {
    document.getElementById('prevPageBtn').addEventListener('click', () => {
        if (currentPage > 1) { currentPage--; applyFiltersAndRender(); }
    });
    document.getElementById('nextPageBtn').addEventListener('click', () => {
        currentPage++; applyFiltersAndRender();
    });
}

function applyFiltersAndRender() {
    let filtered = [...allData];
    const startDate = document.getElementById('filterStartDate').value;
    const endDate = document.getElementById('filterEndDate').value;

    if (startDate) {
        const start = new Date(startDate);
        start.setHours(0,0,0,0);
        filtered = filtered.filter(p => new Date(p.created_at) >= start);
    }
    if (endDate) {
        const end = new Date(endDate);
        end.setHours(23,59,59,999);
        filtered = filtered.filter(p => new Date(p.created_at) <= end);
    }

    renderHistory(filtered);
}

function updatePaginationControls(totalItems) {
    const totalPages = Math.ceil(totalItems / itemsPerPage) || 1;
    document.getElementById('pageInfo').textContent = `பக்கம் ${currentPage} இல் ${totalPages}`;
    document.getElementById('prevPageBtn').disabled = currentPage === 1;
    document.getElementById('nextPageBtn').disabled = currentPage === totalPages;
}

function exportCSV() {
    let filtered = [...allData];
    const startDate = document.getElementById('filterStartDate').value;
    const endDate = document.getElementById('filterEndDate').value;

    if (startDate) {
        const start = new Date(startDate);
        start.setHours(0,0,0,0);
        filtered = filtered.filter(p => new Date(p.created_at) >= start);
    }
    if (endDate) {
        const end = new Date(endDate);
        end.setHours(23,59,59,999);
        filtered = filtered.filter(p => new Date(p.created_at) <= end);
    }

    if (filtered.length === 0) return alert('ஏற்றுமதி செய்ய தரவு இல்லை.');

    let csv = 'தேதி,நேரம்,தொகை,பரிவர்த்தனை எண்,நிலை\\n';
    filtered.forEach(p => {
        const d = new Date(p.created_at);
        const dateStr = d.toLocaleDateString('ta-IN');
        const timeStr = d.toLocaleTimeString('ta-IN');
        const status = p.announced ? 'அறிவிக்கப்பட்டது' : 'நிலுவையில் உள்ளது';
        csv += `${dateStr},${timeStr},${p.amount},${p.transaction_id || ''},${status}\\n`;
    });

    const blob = new Blob([csv], { type: 'text/csv;charset=utf-8;' });
    const url = window.URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `payments_export_${new Date().getTime()}.csv`;
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
}

function updateChart(weeklyData) {
    const ctx = document.getElementById('earningsChart');
    if (!ctx) return;

    const last7Days = [];
    const totals = {};
    const now = new Date();
    
    for (let i = 6; i >= 0; i--) {
        const d = new Date(now);
        d.setDate(d.getDate() - i);
        const dateStr = d.toLocaleDateString('ta-IN', { month: 'short', day: 'numeric' });
        last7Days.push(dateStr);
        totals[dateStr] = 0;
    }

    weeklyData.forEach(p => {
        const dateStr = new Date(p.created_at).toLocaleDateString('ta-IN', { month: 'short', day: 'numeric' });
        if (totals[dateStr] !== undefined) {
            totals[dateStr] += parseFloat(p.amount);
        }
    });

    const dataPoints = last7Days.map(date => totals[date]);

    if (earningsChart) {
        earningsChart.data.labels = last7Days;
        earningsChart.data.datasets[0].data = dataPoints;
        earningsChart.update();
    } else {
        earningsChart = new Chart(ctx, {
            type: 'bar',
            data: {
                labels: last7Days,
                datasets: [{
                    label: 'தினசரி வருவாய் (₹)',
                    data: dataPoints,
                    backgroundColor: '#ff4757', // Accent color
                    borderRadius: 4,
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    legend: { display: false },
                    tooltip: {
                        titleFont: { family: "'JetBrains Mono', monospace" },
                        bodyFont: { family: "'JetBrains Mono', monospace", weight: 'bold' }
                    }
                },
                scales: {
                    x: {
                        grid: { color: '#d1d9e6' },
                        ticks: { color: '#4a5568', font: { family: "'JetBrains Mono', monospace" } }
                    },
                    y: {
                        grid: { color: '#d1d9e6' },
                        ticks: { color: '#4a5568', font: { family: "'JetBrains Mono', monospace" } }
                    }
                }
            }
        });
    }
}

// ── ESP32 STATUS ──────────────────────────────────────────
function checkESP32Status(payments) {
    const dot = document.getElementById('espDot');
    const txt = document.getElementById('espStatusText');

    if (!payments) return;

    const recentAnnounced = payments.some(p => {
        const ageMin = (new Date() - new Date(p.created_at)) / 60000;
        return p.announced === true && ageMin < 60;
    });

    const hasStuckPayment = payments.some(p => {
        const ageMin = (new Date() - new Date(p.created_at)) / 60000;
        return p.announced === false && ageMin > 2;
    });

    if (recentAnnounced) {
        dot.className = 'esp-dot online';
        txt.textContent = 'சாதனம் இயங்குகிறது';
    } else if (hasStuckPayment) {
        dot.className = 'esp-dot offline';
        txt.textContent = 'சாதனம் முடங்கியுள்ளது';
    } else {
        dot.className = 'esp-dot';
        txt.textContent = 'சாதனத்திற்காக காத்திருக்கிறது';
    }
}

// ── HELPERS ───────────────────────────────────────────────
function sum(arr) {
    return arr.reduce((s, p) => s + parseFloat(p.amount || 0), 0);
}

function setEl(id, val) {
    const el = document.getElementById(id);
    if (el) el.textContent = val;
}

function formatCurrency(num) {
    return parseFloat(num).toLocaleString('ta-IN', { minimumFractionDigits: 2, maximumFractionDigits: 2 });
}

function formatTimeAgo(date) {
    const s = Math.floor((new Date() - date) / 1000);
    if (s < 60)  return `${s} வினாடிகளுக்கு முன்`;
    const m = Math.floor(s / 60);
    if (m < 60)  return `${m} நிமிடங்களுக்கு முன்`;
    const h = Math.floor(m / 60);
    if (h < 24)  return `${h} மணிநேரங்களுக்கு முன்`;
    return date.toLocaleDateString('ta-IN');
}

function animCount(el, from, to, duration, isCurrency) {
    const start = performance.now();
    function step(now) {
        const progress = Math.min((now - start) / duration, 1);
        const ease = 1 - Math.pow(1 - progress, 3);
        const val = from + (to - from) * ease;
        el.textContent = isCurrency ? formatCurrency(val) : Math.floor(val);
        if (progress < 1) requestAnimationFrame(step);
    }
    requestAnimationFrame(step);
}

// ── START ─────────────────────────────────────────────────
document.addEventListener('DOMContentLoaded', init);
