# Okular Custom for Fedora 44

Fedora’nın Okular 26.08.3 kaynak RPM’i üzerine hazırlanmış iki yama içerir. Hazır RPM’ler Fedora 44 x86_64 içindir.

- **Freehand Line** kalınlığı 0,1–0,9 aralığında onda birer adımla seçilebilir. Mevcut 1 ve üzeri seçenekler korunur. Yeni profiller 0,3 ile başlar ve Özellikler penceresi `0,45` gibi değerleri kabul eder. PDF kaydedilip yeniden açıldığında ondalıklı kalınlık korunur.
- **Orta fare tuşuyla otomatik kaydırma** için belge üzerinde tekerleğe basılı tutup fareyi aşağı veya yukarı çekin. Fare başlangıç noktasından uzaklaştıkça belge o yönde daha hızlı akar. Fareyi sabit tutsanız da sayfalar arasında kaydırma sürer. Başlangıç noktasına dönmek veya tuşu bırakmak hareketi durdurur. Bu hareket Freehand Line açıkken de çalışır ve tek sayfa görünümü seçiliyse tuş bırakıldığında görünüm geri gelir. Yakınlaştırmak için `Ctrl` basılıyken tekerleği çevirin.

## Kurulum

[GitHub Releases](../../releases) sayfasından `okular`, `okular-libs`, `okular-part` RPM’lerini ve `SHA256SUMS` dosyasını aynı dizine indirin. Okular’ı kapattıktan sonra o dizinde çalıştırın.

```bash
sha256sum -c --ignore-missing SHA256SUMS
sudo dnf --disable-repo='*' install \
  ./okular{,-libs,-part}-26.08.3-1.fc44.ink3.x86_64.rpm
rpm -q okular okular-libs okular-part
```

Yerel derlemeden çıkan RPM’ler Fedora imzası taşımaz. Sağlama toplamları indirilen dosyaların sürümdeki çıktılarla eşleştiğini doğrular. Üç RPM tek işlemde kurulmalıdır. Daha önce kaydedilmiş Freehand Line araç kalınlığı önceliklidir. Mevcut bir profilde 0,3’ü kullanmak için araç çubuğundan bir kez seçin.

Fedora paketlerine dönmek için, başlangıçta kurulu sürümün imzalı `okular`, `okular-libs` ve `okular-part` RPM’lerini aynı dizinde bulundurun. Bu proje için başlangıç sürümü `26.08.3-1.fc44` idi.

```bash
rpmkeys --checksig ./okular{,-libs,-part}-26.08.3-1.fc44.x86_64.rpm
sudo dnf --disable-repo='*' downgrade \
  ./okular{,-libs,-part}-26.08.3-1.fc44.x86_64.rpm
```

## Flatpak ile birlikte kullanım

Kısayol Flatpak sürümünü açıyorsa yamalı sürümü `/usr/bin/okular` ile başlatabilirsiniz. PDF’lerin de yamalı sürümle açılması için mevcut bir kullanıcı kısayolu yoksa Fedora kısayolunu kullanıcı dizinine kopyalayıp komutunu sabitleyin.

```bash
launcher="$HOME/.local/share/applications/org.kde.okular.desktop"
if [[ ! -e "$launcher" ]]; then
    mkdir -p "$(dirname -- "$launcher")"
    sed 's|^Exec=okular %U$|Exec=/usr/bin/okular %U|' \
        /usr/share/applications/org.kde.okular.desktop > "$launcher"
fi
```

Eski başlatma davranışına dönmek için bu kullanıcı kısayolunu başka bir dizine taşıyın. Flatpak ve Fedora sürümlerinin Okular ayarları kendi profillerinde saklanır.

## Fedora 44’te derleme

Depo, [Fedora’nın paket tarifi](rpmbuild/SPECS/okular.spec) ile [ondalıklı kalınlık](rpmbuild/SOURCES/okular-fractional-ink-width.patch) ve [orta tuşla kaydırma](rpmbuild/SOURCES/okular-middle-button-scroll.patch) yamalarını içerir. Kaynak hazırlama betiği [Fedora’nın kaynak RPM’ini](https://download.fedoraproject.org/pub/fedora/linux/updates/44/Everything/source/tree/Packages/o/okular-26.08.3-1.fc44.src.rpm) indirir, SHA-256 değerini ve RPM imzasını doğrular ve kaynak arşivini çıkarır.

```bash
./prepare-source.sh
sudo dnf builddep rpmbuild/SPECS/okular.spec
mkdir -p .cache/tmp
CMAKE_GENERATOR=Ninja rpmbuild -ba --noclean \
  --define "_topdir $(pwd -P)/rpmbuild" \
  --define "_tmppath $(pwd -P)/.cache/tmp" rpmbuild/SPECS/okular.spec
```

İkili RPM’ler `rpmbuild/RPMS/x86_64/`, yamalı kaynak RPM’i `rpmbuild/SRPMS/` altında üretilir. Paket tarifinden bağımsız uygulamak için Okular 26.08.3 kaynak kökünde her yamayı `patch -p1` ile uygulayın.

## Test

Derlemeden sonra `bash tests/run.sh` çalıştırın. Testler paketlerden ikili dosyaları çıkarır ve geçici Okular profilleriyle çalışır. Çizim önizlemesini, PDF’nin yeniden açılmasını ve kalınlık seçiminin saklanmasını kontrol eder. Kaydırma testi hızın mesafeye göre artmasını, fare sabitken hareketin sürmesini, iki yönde belge uçlarına ulaşmayı, tek sayfa görünümünün geri gelmesini ve `Ctrl` + tekerlekle yakınlaştırmayı doğrular. Örnek PDF ve günlükler `tests/run.*` dizininde oluşur.

Önizleme ve PDF aynı kalınlığı nokta cinsinden kullanır. Test koşullarında Qt ile Poppler’ın kenar yumuşatması arasında bir pikselin altında fark ölçülmüştür.

Kaynak dosyalarının mevcut lisans bildirimleri geçerlidir. [GNU GPL v2 lisans metni](LICENSE) depodadır.
