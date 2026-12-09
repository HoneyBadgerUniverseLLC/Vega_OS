// SPDX-License-Identifier: GPL-3.0-only
// Store only a newly generated Vega pairing, received via standard input.
import Foundation
import Security

guard CommandLine.arguments.count == 2 else { exit(2) }
let host = CommandLine.arguments[1]
guard host.range(of: #"^[0-9]{1,3}(\.[0-9]{1,3}){3}$"#, options: .regularExpression) != nil else { exit(2) }
let data = FileHandle.standardInput.readDataToEndOfFile()
guard data.count == 64,
      data.allSatisfy({ (48...57).contains($0) || (97...102).contains($0) }) else { exit(2) }
let query: [String: Any] = [
    kSecClass as String: kSecClassGenericPassword,
    kSecAttrService as String: "Vega/OS TLS " + host,
    kSecAttrAccount as String: NSUserName()
]
var item = query
item[kSecValueData as String] = data
var result = SecItemAdd(item as CFDictionary, nil)
if result == errSecDuplicateItem {
    result = SecItemUpdate(query as CFDictionary, [kSecValueData as String: data] as CFDictionary)
}
if result != errSecSuccess {
    FileHandle.standardError.write(Data("Keychain save failed (OSStatus \(result)).\n".utf8))
    exit(1)
}
