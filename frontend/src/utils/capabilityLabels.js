const SENSOR_META_MAP = {
  air_temperature: { key: 'airTemperature', label: '空气温度', unit: '°C', color: '#38bdf8' },
  air_humidity: { key: 'airHumidity', label: '空气湿度', unit: '%', color: '#22c55e' },
  co2: { key: 'co2', label: '二氧化碳', unit: 'ppm', color: '#f59e0b' },
  air_quality: { key: 'airQuality', label: '空气质量', unit: '', color: '#14b8a6' },
  light_intensity: { key: 'lightIntensity', label: '光照强度', unit: 'lx', color: '#a78bfa' },
  smoke: { key: 'smoke', label: '烟雾浓度', unit: '', color: '#94a3b8' },
  flame: { key: 'flame', label: '火焰报警', unit: '', color: '#fb7185' },
  soil_temperature: { key: 'soilTemperature', label: '土壤温度', unit: '°C', color: '#fb7185' },
  soil_humidity: { key: 'soilHumidity', label: '土壤湿度', unit: '%', color: '#60a5fa' },
  soil_ph: { key: 'soilPh', label: '土壤酸碱度', unit: 'pH', color: '#818cf8' },
  soil_nitrogen: { key: 'soilNitrogen', label: '土壤氮含量', unit: 'mg/kg', color: '#34d399' },
  soil_phosphorus: { key: 'soilPhosphorus', label: '土壤磷含量', unit: 'mg/kg', color: '#fbbf24' },
  soil_potassium: { key: 'soilPotassium', label: '土壤钾含量', unit: 'mg/kg', color: '#f97316' },
}

const ACTUATOR_LABEL_MAP = {
  fan: '风扇',
  pump: '水泵',
  light: '补光灯',
  backup: '备用执行器',
  heater: '加热器',
  humidifier: '加湿器',
  alarm: '报警器',
  buzzer: '蜂鸣器',
}

export function normalizeCapabilityId(value) {
  return String(value || '')
    .trim()
    .replace(/([a-z0-9])([A-Z])/g, '$1_$2')
    .replace(/[\s-]+/g, '_')
    .replace(/__+/g, '_')
    .toLowerCase()
}

export function getSensorMeta(sensorId) {
  const normalized = normalizeCapabilityId(sensorId)
  const meta = SENSOR_META_MAP[normalized]
  if (meta) {
    return {
      id: normalized,
      key: meta.key,
      label: meta.label,
      unit: meta.unit,
      color: meta.color,
    }
  }

  return {
    id: normalized,
    key: normalized,
    label: String(sensorId || normalized || '--'),
    unit: '',
    color: '#64748b',
  }
}

export function getSensorLabel(sensorId) {
  return getSensorMeta(sensorId).label
}

export function getActuatorLabel(actuatorId) {
  const raw = String(actuatorId || '').trim()
  const normalized = normalizeCapabilityId(actuatorId)

  const backupMatch = normalized.match(/^backup_?(\d+)$/)
  if (backupMatch) return `备用执行器 ${backupMatch[1]}`
  if (normalized === 'backup' || /^备用执行器\s*\d*$/u.test(raw)) return raw || '备用执行器'

  return ACTUATOR_LABEL_MAP[normalized] || String(actuatorId || normalized || '--')
}

export function getCapabilityLabel(value) {
  const normalized = normalizeCapabilityId(value)
  if (!normalized) return '--'
  if (SENSOR_META_MAP[normalized]) return SENSOR_META_MAP[normalized].label
  if (ACTUATOR_LABEL_MAP[normalized]) return ACTUATOR_LABEL_MAP[normalized]
  return String(value)
}

