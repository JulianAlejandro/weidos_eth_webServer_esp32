from cryptography import x509
from cryptography.x509.oid import NameOID
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import rsa
import datetime, os

key = rsa.generate_private_key(65537, 2048)

subject = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, 'esp32')])

cert = (x509.CertificateBuilder()
    .subject_name(subject)
    .issuer_name(subject)
    .public_key(key.public_key())
    .serial_number(12345)
    .not_valid_before(datetime.datetime(2024, 1, 1))
    .not_valid_after(datetime.datetime(2035, 1, 1))
    .sign(key, hashes.SHA256()))

os.makedirs('data', exist_ok=True)
with open('data/cert.pem', 'wb') as f:
    f.write(cert.public_bytes(serialization.Encoding.PEM))
with open('data/key.pem', 'wb') as f:
    f.write(key.private_bytes(
        serialization.Encoding.PEM,
        serialization.PrivateFormat.TraditionalOpenSSL,
        serialization.NoEncryption()))

print("Certificado generado en data/cert.pem y data/key.pem")
