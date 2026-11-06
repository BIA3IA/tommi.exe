# Memoria nuova: l'aula del primo bacio (docs/piano-espansione.md). Per ora solo i punti
# d'aggancio della mappa; scene ed enigma arrivano nella tappa dell'aula.

@aula_arrival
if seen_aula_arrival -> aula_skip
set seen_aula_arrival
: Un'aula universitaria. Le luci sono accese, ma non c'è nessuno a lezione.
CAT: Questa non è nemmeno la vostra lezione.
end

@aula_skip
end

@aula_projector
: Il proiettore ronza. Sullo schermo, una slide: "LEZIONE 7".
end

@aula_lectern
: La cattedra. Un microfono spento e un pennarello senza tappo.
end

@aula_sign
: Un cartello: L'AULA CHIUDE ALLE 20:00.
end

@aula_poster
: Un poster: "ENTRA NEL TEAM IT DI POLINETWORK. LINK IN BIO!"
CAT: C'è un QR code. Non inquadrarlo.
end

@aula_desk
: Un banco con un PC spento.
end

@bia_aula
BIA: Ehi.
end
