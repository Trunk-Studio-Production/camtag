import SwiftUI

// Al posto della finestra di scelta del browser: gli X3 vicini, il più vicino in cima.
struct DevicePicker: View {
    @ObservedObject var ble: BleBridge

    var body: some View {
        NavigationStack {
            List {
                Section {
                    if ble.found.isEmpty {
                        HStack(spacing: 12) {
                            ProgressView()
                            Text(Lang.tr("Cerco…", "Searching…")).foregroundStyle(.secondary)
                        }
                    }
                    ForEach(ble.found.sorted { $0.rssi > $1.rssi }) { d in
                        Button { ble.choose(d.id) } label: {
                            HStack {
                                Text(d.name).foregroundStyle(.primary)
                                Spacer()
                                Image(systemName: "cellularbars", variableValue: level(d.rssi)).foregroundStyle(.secondary)
                            }
                        }
                    }
                } footer: {
                    Text(Lang.tr("Sull'X3 tieni premuto X finché compare BLUETOOTH.",
                                 "On the X3, hold X until BLUETOOTH appears."))
                }
            }
            .navigationTitle(Lang.tr("Scegli il CamTag", "Choose the CamTag"))
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .cancellationAction) {
                    Button(Lang.tr("Annulla", "Cancel")) { ble.picking = false }
                }
            }
        }
        .presentationDetents([.medium, .large])
    }

    // Segnale da -95 dBm (niente) a -50 (vicinissimo).
    private func level(_ rssi: Int) -> Double { min(1, max(0, Double(rssi + 95) / 45)) }
}
