/* Offizieller Treiber Manager 
 * Ein Subsystem welches zum Managen von Treibern (überraschung) da ist
 * Seine Aufgaben bestehen aus folgendem:
 * - Default Treiber laden
 * - Nach erfolgreiches Default laden auf der Disk nach Treibern suchen
 * - Eventuelle Treiber erneut laden
 * - Treiber verschiedenen Geräten Zuweisen
 * - "drvman" Settings auf Disk verwalten
 * - Falls Disk nicht ansprechbar in DefaultConfig laden */